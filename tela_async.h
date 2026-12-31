// O ENVIO DA TELA EM PARALELO (leva 101).
//
// O Arduino_Canvas::flush() da biblioteca manda os 466x466 pixels ao painel
// em pedacos de 1024 e ESPERA cada um (polling): ~46 ms com o processador
// parado. Os comentarios antigos da cadencia supunham um envio por DMA "por
// tras" que o desenho seguinte podia atropelar; ele nao existe, o envio
// sempre terminou dentro do proprio flush().
//
// Aqui o flush() so COPIA o quadro pronto para um segundo buffer (PSRAM) e
// avisa uma tarefa no outro nucleo (core 0), que faz o envio. O loop (core 1)
// ja volta a desenhar no buffer de sempre. Como o jogo continua desenhando
// no mesmo buffer de antes, nenhuma tela muda de comportamento -- so o
// envio sai do caminho.
//
// Regras:
// - Um flush() novo espera o envio anterior acabar (nunca dois de uma vez).
// - QUALQUER outro comando ao painel (brilho...) tem de passar por
//   telaEspera()/telaLibera(): o barramento QSPI e um so.
// - Se faltar memoria ou a tarefa nao nascer, cai no flush() da biblioteca.
#pragma once
#ifdef ESP_PLATFORM
#include <Arduino_GFX_Library.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>

class TelaAsync : public Arduino_Canvas {
 public:
  TelaAsync(int16_t w, int16_t h, Arduino_G *out) : Arduino_Canvas(w, h, out) {}

  bool begin(int32_t speed = GFX_NOT_DEFINED) override {
    if (!Arduino_Canvas::begin(speed)) return false;
    const size_t tam = (size_t)WIDTH * HEIGHT * 2;
    _envio = (uint16_t *)heap_caps_aligned_alloc(16, tam, MALLOC_CAP_SPIRAM);
    _livre = xSemaphoreCreateBinary();
    if (_envio && _livre) {
      xSemaphoreGive(_livre);
      // Pilha na PSRAM: a memoria interna e a que falta quando a busca
      // de atualizacao abre o HTTPS (min de 3 KB medido na leva 101).
      // A tarefa nao grava na flash, entao pode. Se nao der, interna.
      if (xTaskCreatePinnedToCoreWithCaps(tarefa, "tela", 4096, this, 1, &_tarefa, 0,
                                          MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS) {
        _async = true;
        pilhaPsram = true;
        return true;
      }
      if (xTaskCreatePinnedToCore(tarefa, "tela", 4096, this, 1, &_tarefa, 0) == pdPASS) {
        _async = true;
        return true;
      }
    }
    // sem memoria ou sem tarefa: segue sincrono, como sempre foi
    if (_envio) { heap_caps_free(_envio); _envio = nullptr; }
    Serial.println("tela: envio em paralelo INDISPONIVEL, segue sincrono");
    return true;
  }

  void flush(bool force_flush = false) override {
    if (!_async) {
      uint32_t t0 = millis();
      Arduino_Canvas::flush(force_flush);
      envioMs = millis() - t0;
      return;
    }
    uint32_t t0 = millis();
    xSemaphoreTake(_livre, portMAX_DELAY);      // o envio anterior acabou
    uint32_t t1 = millis();
    memcpy(_envio, _framebuffer, (size_t)WIDTH * HEIGHT * 2);
    uint32_t t2 = millis();
    esperaMs = t1 - t0;
    copiaMs = t2 - t1;
    xTaskNotifyGive(_tarefa);                   // manda; o semaforo volta no fim
  }

  // para comandos ao painel fora do flush (brilho): segura o barramento
  // quanto da pilha da tarefa nunca foi usado (bytes), para o HEALTH
  uint32_t pilhaSobra() const { return _tarefa ? (uint32_t)uxTaskGetStackHighWaterMark(_tarefa) : 0; }
  bool pilhaPsram = false;
  void espera() { if (_async) xSemaphoreTake(_livre, portMAX_DELAY); }
  void libera() { if (_async) xSemaphoreGive(_livre); }

  bool async() const { return _async; }
  // as medicoes que o HEALTH mostra
  volatile uint32_t envioMs = 0, copiaMs = 0, esperaMs = 0;

 private:
  static void tarefa(void *arg) {
    TelaAsync *t = (TelaAsync *)arg;
    for (;;) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      uint32_t t0 = millis();
      t->_output->draw16bitRGBBitmap(t->_output_x, t->_output_y, t->_envio, t->WIDTH, t->HEIGHT);
      t->envioMs = millis() - t0;
      xSemaphoreGive(t->_livre);
      // O envio fica em espera ativa ~57 ms: sem esta folga a IDLE do
      // core 0 nunca roda e o watchdog reinicia a placa (coredump da
      // leva 101, no treino de defesa com o Wi-Fi fazendo TLS ao lado).
      vTaskDelay(1);
    }
  }

  uint16_t *_envio = nullptr;
  SemaphoreHandle_t _livre = nullptr;
  TaskHandle_t _tarefa = nullptr;
  bool _async = false;
};
#endif
