// timer_pusher.cc
// Periodically POST "alarm_triggered" to a webhook every 10 seconds.
// Uses existing http_client_post helper in the repo.

#include <string>
#include <cstring>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"
#include "http_client_request.h"
#include "timer_pusher.h"

static const char *TAG = "TIMER_PUSHER";

static const char *WEBHOOK_URL = "https://api.coze.cn/api/trigger/v1/webhook/biz_id/bot_platform/hook/1000000000585263874";
static const char *BEARER_TOKEN = "QiGZjKiC";

static TaskHandle_t s_timer_task = NULL;
static bool s_running = false;


static void timer_pusher_task(void *arg)
{
    ESP_LOGI(TAG, "timer_pusher_task started");
    while (s_running) {
        // build headers
        http_req_header_t header[] = {
            {"Authorization", BEARER_TOKEN},
            {"Content-Type", "application/json"},
            {NULL, NULL}
        };

        // The webhook expects Authorization: Bearer <token>
        // The helper expects exact header values, so prepend "Bearer " here.
        char auth_buf[64] = {0};
        snprintf(auth_buf, sizeof(auth_buf), "Bearer %s", BEARER_TOKEN);
        header[0].value = auth_buf;

        // body
        const char *body = "{\"alarm_triggered\":\"test\"}";

    // Log the outgoing webhook content for debugging (use printf to ensure visible on UART)
    printf("Posting webhook to: %s\n", WEBHOOK_URL);
    printf("Headers: Authorization=%s, Content-Type=%s\n", auth_buf, header[1].value);
    printf("Body: %s\n", body);

    http_response_t resp = {0};
    esp_err_t ret = http_client_post(WEBHOOK_URL, header, (char *)body, &resp);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Webhook posted, resp_len=%d", resp.body_len);
            if (resp.body) {
                // print response body at INFO level so it's visible in most log configs
                ESP_LOGI(TAG, "Resp body: %.*s", resp.body_len, resp.body);
                free(resp.body);
            } else {
                ESP_LOGI(TAG, "Resp body: <empty>");
            }
        } else {
            ESP_LOGE(TAG, "http_client_post failed: %s", esp_err_to_name(ret));
        }

    // wait defined interval
    vTaskDelay(pdMS_TO_TICKS(TIMER_PUSH_INTERVAL_MS));
    }
    ESP_LOGI(TAG, "timer_pusher_task exiting");
    s_timer_task = NULL;
    vTaskDelete(NULL);
}

void timer_pusher_start()
{
    if (s_running) {
        ESP_LOGW(TAG, "timer_pusher already running");
        return;
    }
    s_running = true;
    BaseType_t r = xTaskCreate(timer_pusher_task, "timer_pusher", 4096, NULL, tskIDLE_PRIORITY + 5, &s_timer_task);
    if (r != pdPASS) {
        ESP_LOGE(TAG, "Failed to create timer_pusher task");
        s_running = false;
    }
}

void timer_pusher_stop()
{
    if (!s_running) {
        return;
    }
    s_running = false;
    // task will exit on next loop; if immediate stop needed, delete task
    if (s_timer_task) {
        // give some time for task to exit
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
