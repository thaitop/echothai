/* SPDX-License-Identifier: Apache-2.0 */
/* vtts_pie.c -- ESP32-S31 kernels for vtts (CrossPoint/EchoThai port).
 * int8 dots use the PIE SIMD unit, which only core 1 has; anything else falls back to the
 * scalar loop. Float passes split between core 1 and a helper task on core 0. */
#if defined(ESP_PLATFORM)
#include "sdkconfig.h"
#endif
#if CONFIG_IDF_TARGET_ESP32S31
#include <stdint.h>

#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include "vtts_port.h"

volatile int g_vtts_pie = 1;

/* The synthesizer's lookup tables live in PSRAM, not internal RAM. */
void* vtts_table_alloc(size_t n) { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT); }

static int32_t dot_ref(const int8_t* a, const int8_t* b, int n) {
  int32_t s = 0;
  for (int i = 0; i < n; i++) s += (int32_t)a[i] * (int32_t)b[i];
  return s;
}

// n > 0, n % 16 == 0, a and b 16-byte aligned. XACC is 40 bits; |sum| <= n * 127^2 fits 32.

// unrolled by two with q0/q1 and q2/q3 alternating, so no multiply waits on the load before it;
// reads exactly n bytes of each operand
static inline __attribute__((always_inline)) int32_t dot_pie3(const int8_t* a, const int8_t* b, int n) {
  register const int8_t* pa __asm__("a0") = a;
  register const int8_t* pb __asm__("a1") = b;
  register int pc __asm__("a2") = ((n >> 4) - 1) >> 1;
  register int rem __asm__("a4") = ((n >> 4) - 1) & 1;
  register int32_t r __asm__("a3");
  __asm__ volatile(
      "esp.zero.xacc\n"
      "esp.vld.128.ip q0, %1, 16\n"
      "esp.vld.128.ip q1, %2, 16\n"
      "beqz %3, 2f\n"
      "esp.lp.setup 0, %3, 1f\n"
      "esp.vmulas.s8.xacc.ld.ip q2, %1, 16, q0, q1\n"
      "esp.vld.128.ip q3, %2, 16\n"
      "esp.vmulas.s8.xacc.ld.ip q0, %1, 16, q2, q3\n"
      "1: esp.vld.128.ip q1, %2, 16\n"
      "2: beqz %4, 3f\n"
      "esp.vmulas.s8.xacc.ld.ip q2, %1, 16, q0, q1\n"
      "esp.vld.128.ip q3, %2, 16\n"
      "esp.vmulas.s8.xacc q2, q3\n"
      "j 4f\n"
      "3: esp.vmulas.s8.xacc q0, q1\n"
      "4: esp.movx.r.xacc.l %0\n"
      : "=r"(r), "+r"(pa), "+r"(pb), "+r"(pc), "+r"(rem)
      :
      : "memory");
  return r;
}


/* Bit-exact check of the PIE dot against the scalar one over 64 offsets. Returns mismatches. */
int vtts_pie_selftest(int8_t* a, int8_t* b, int n) {
  uint32_t s = 12345u;
  for (int i = 0; i < n + 16 * 64; i++) {
    s = s * 1103515245u + 12345u;
    a[i] = (int8_t)(s >> 16);
    s = s * 1103515245u + 12345u;
    b[i] = (int8_t)(s >> 16);
  }
  int bad = 0;
  for (int t = 0; t < 64; t++)
    if (dot_pie3(a, b + 16 * t, n) != dot_ref(a, b + 16 * t, n)) bad++;
  return bad;
}

static inline int pie_ok(const void* a, const void* b, int n) {
  return g_vtts_pie && xPortGetCoreID() == 1 && n > 0 && (n & 15) == 0 && (((uintptr_t)a | (uintptr_t)b) & 15) == 0;
}

int32_t vtts_dot_s8s8(const int8_t* a, const int8_t* b, int n) { return pie_ok(a, b, n) ? dot_pie3(a, b, n) : dot_ref(a, b, n); }

void vtts_dots_s8s8(const int8_t* w, const int8_t* x, int stride, int n, int len, int32_t* out) {
  const int fast = pie_ok(w, x, len) && (stride & 15) == 0;
  for (int t = 0; t < n; t++) out[t] = fast ? dot_pie3(w, x + (long)t * stride, len) : dot_ref(w, x + (long)t * stride, len);
}

/* Float passes: the top half of [0, n) runs on a helper task on core 0. */
static TaskHandle_t s_helper;
static SemaphoreHandle_t s_go, s_done;
static vtts_par_fn s_fn;
static void* s_ctx;
static int s_lo, s_hi;

static void helper(void* arg) {
  (void)arg;
  for (;;) {
    xSemaphoreTake(s_go, portMAX_DELAY);
    s_fn(s_lo, s_hi, s_ctx);
    xSemaphoreGive(s_done);
  }
}

void vtts_par_run(vtts_par_fn fn, int n, void* ctx) {
  if (!s_helper) {
    s_go = xSemaphoreCreateBinary();
    s_done = xSemaphoreCreateBinary();
    if (!s_go || !s_done || xTaskCreatePinnedToCore(helper, "vttshelp", 8192, NULL, 2, &s_helper, 0) != pdPASS) {
      s_helper = NULL;
    }
  }
  const int m = n / 2;
  if (!s_helper || n < 2) {
    fn(0, n, ctx);
    return;
  }
  s_fn = fn;
  s_ctx = ctx;
  s_lo = m;
  s_hi = n;
  xSemaphoreGive(s_go);
  fn(0, m, ctx);
  xSemaphoreTake(s_done, portMAX_DELAY);
}
#endif
