#include "duco.h"
#include "mining.h"

#include "esphome/core/application.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "esphome/components/network/util.h"
#include "esphome/components/json/json_util.h"

#include <algorithm>
#include <cctype>

#include <esp_http_client.h>
#include <soc/soc_caps.h>

#ifdef USE_DUCO_CERT_BUNDLE
#include "esp_crt_bundle.h"
#endif

namespace esphome::duco {

void Duco::loop() {
  this->update_sensors();

  if (!network::is_connected()) {
    this->configuration->is_ready = false;
    this->fetch_scheduled_ = false;
    return;
  }

#ifdef USE_WEBSERVER
  if (this->configuration->DUCO_USER.empty() ||
      this->configuration->RIG_IDENTIFIER.empty()) {
    this->configuration->is_ready = false;
    return;
  }
#endif

  uint32_t current_time = millis();
  if (current_time - this->last_check_time_ >= CHECK_INTERVAL) {
    this->last_check_time_ = current_time;
    check_for_problem();
  }

  if (this->configuration->is_ready)
    return;

  if (!this->fetch_scheduled_) {
    this->fetch_scheduled_ = true;
    this->last_fetch_time_ = current_time;
    this->fetch_interval_ = 2000U + (random_uint32() % 13001U);  // 2..15 s cold-start jitter
    return;
  }
  if (current_time - this->last_fetch_time_ < this->fetch_interval_) {
    return;
  }
  this->last_fetch_time_ = current_time;
  this->fetch_interval_ = CHECK_INTERVAL + (random_uint32() % 15001U);  // base + 0..15 s jitter
  this->fetch_pool_node();
}

void Duco::start() {
  this->job[0] = new MiningJob(0, this->configuration, this);
  xTaskCreatePinnedToCore(Duco::duco_thread_entry, "Miner/0", 10000, (void *) this->job[0], 1, &this->miner_handles[0], 0);

#if (SOC_CPU_CORES_NUM >= 2)
  this->job[1] = new MiningJob(1, this->configuration, this);
  xTaskCreatePinnedToCore(Duco::duco_thread_entry, "Miner/1", 10000, (void *) this->job[1], 1, &this->miner_handles[1], 1);
#endif

  ESP_LOGCONFIG(TAG, "Duco started...");
}  // start()

void Duco::stop() {
  if (this->configuration != nullptr) {
    this->configuration->is_ready = false;
  }

  if (this->miner_handles[0] != nullptr) {
    vTaskDelete(this->miner_handles[0]);
    this->miner_handles[0] = nullptr;
    if (this->job[0] != nullptr) {
      delete this->job[0];
      this->job[0] = nullptr;
    }
  }
#if (SOC_CPU_CORES_NUM >= 2)
  if (this->miner_handles[1] != nullptr) {
    vTaskDelete(this->miner_handles[1]);
    this->miner_handles[1] = nullptr;
    if (this->job[1] != nullptr) {
      delete this->job[1];
      this->job[1] = nullptr;
    }
  }
#endif
  vTaskDelay(pdMS_TO_TICKS(50));

  ESP_LOGCONFIG(TAG, "Duco stopped.");
}  // stop()

void Duco::duco_thread_entry(void *params) {
  if (params == nullptr) {
    vTaskDelete(nullptr);
    return;
  }

  MiningJob *current_job = static_cast<MiningJob *>(params);
  ESP_LOGCONFIG(TAG, "[MINER] %d Started...", xPortGetCoreID());

  for (;;) {
    current_job->mine();
  }  // for(;;)

  vTaskDelete(NULL);
}  // duco_function()

bool Duco::fetch_pool_node() {
  ESP_LOGI(TAG, "Fetching active node from Poolpicker...");
  this->configuration->is_ready = false;

  const char *poolpicker_url = "https://server.duinocoin.com/getPool";
  std::string user_agent = "esphome/" + esphome::App.get_name() + " (" + DUCO_VERSION + ")";

  esp_http_client_config_t config = {};
  config.url = poolpicker_url;
  config.method = HTTP_METHOD_GET;
  config.timeout_ms = POOLPICKER_TIMEOUT_MS;
  config.user_agent = user_agent.c_str();
#ifdef USE_DUCO_CERT_BUNDLE
  config.crt_bundle_attach = esp_crt_bundle_attach;
#endif

  esp_http_client_handle_t client = esp_http_client_init(&config);
  if (client == nullptr) {
    ESP_LOGE(TAG, "Failed to initialize HTTP Client");
    this->status_set_warning();
    return false;
  }

  esp_http_client_set_header(client, "Accept", "application/json");

  esp_err_t err = esp_http_client_open(client, 0);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "Connection to %s failed: %s", poolpicker_url, esp_err_to_name(err));
    esp_http_client_cleanup(client);
    this->status_set_warning();
    return false;
  }

  int64_t content_length = esp_http_client_fetch_headers(client);
  int status_code = esp_http_client_get_status_code(client);

  if (status_code == 429) {
    ESP_LOGE(TAG, "Rate limit exceeded (429)!");
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    this->status_set_warning();
    return false;
  }

  if (status_code != 200) {
    ESP_LOGW(TAG, "Unexpected status code from Poolpicker: %d", status_code);
    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    this->status_set_warning();
    return false;
  }

  std::string json_body;
  if (content_length > 0 && content_length <= 3072) {
    json_body.reserve(content_length);
  }

  char recv_buffer[128];
  int bytes_read = 0;
  while ((bytes_read = esp_http_client_read(client, recv_buffer, sizeof(recv_buffer) - 1)) > 0) {
    json_body.append(recv_buffer, bytes_read);
    if (json_body.length() > 3072) {
      ESP_LOGE(TAG, "Response too large. Potential memory flood protected.");
      break;
    }
  }

  esp_http_client_close(client);
  esp_http_client_cleanup(client);

  if (json_body.empty() || json_body.length() > 3072) {
    ESP_LOGE(TAG, "Invalid or empty response body.");
    this->status_set_warning();
    return false;
  }

  ESP_LOGD(TAG, "Extracted genuine JSON: %s", json_body.c_str());

  bool parse_success = esphome::json::parse_json(json_body, [this](JsonObject root) -> bool {
    if (root["ip"].is<JsonVariant>() && root["port"].is<JsonVariant>()) {
      std::string pool_ip = root["ip"].as<std::string>();
      uint16_t pool_port = root["port"].as<uint16_t>();
      std::string pool_name = root["name"].is<JsonVariant>() ? root["name"].as<std::string>() : "DucoNode";

      this->configuration->host = pool_ip;
      this->configuration->port = pool_port;
      this->configuration->node_id = pool_name;

      ESP_LOGI(TAG, "Poolpicker successfully parsed! Target Node: %s -> %s:%d", pool_name.c_str(), pool_ip.c_str(),
               pool_port);

      this->configuration->is_ready = true;
      this->status_clear_warning();
      return true;
    }
    return false;
  });

  if (!parse_success) {
    ESP_LOGE(TAG, "JSON fields validation failed. Schema mismatch.");
    this->status_set_warning();
  }

  return parse_success;
}

void Duco::update_sensors() {
  uint32_t current_time = millis();
  bool is_system_ready = this->configuration->is_ready.load(std::memory_order_relaxed);

#ifdef USE_BINARY_SENSOR
  if (this->status_ != nullptr && this->status_->state != is_system_ready) {
    this->status_->publish_state(is_system_ready);
  }
#endif

#ifdef USE_TEXT_SENSOR
  if (this->pool_ != nullptr) {
    std::string current_pool = is_system_ready ? this->configuration->host : "";
    if (this->pool_->state != current_pool) {
      this->pool_->publish_state(current_pool);
    }
  }
#endif

  if (this->last_sensor_update_ == 0 || (current_time - this->last_sensor_update_ >= UPDATE_INTERVAL)) {
    this->last_sensor_update_ = current_time;

#ifdef USE_TEXT_SENSOR
    if (this->cores_status_ != nullptr) {
      std::string current_cores_status = "";
      current_cores_status.reserve(SOC_CPU_CORES_NUM);

      for (uint8_t i = 0; i < SOC_CPU_CORES_NUM; i++) {
        bool core_state_problem = false;
        if (this->miner_handles[i] != nullptr) {
          eTaskState state = eTaskGetState(this->miner_handles[i]);
          core_state_problem = (state == eDeleted || state == eInvalid);
        }
        if (core_state_problem) {
          current_cores_status += "~";
        } else if (this->job[i] == nullptr) {
          current_cores_status += "-";
        } else if (this->job[i]->problem()) {
          current_cores_status += "X";
        } else {
          current_cores_status += "*";
        }
      }
      if (this->cores_status_->state != current_cores_status) {
        this->cores_status_->publish_state(current_cores_status);
      }
    }
#endif

#ifdef USE_SENSOR
    if (!is_system_ready) {
      if (this->hashrate_ != nullptr && !std::isnan(this->hashrate_->state)) {
        this->hashrate_->publish_state(NAN);
      }
      if (this->ping_ != nullptr && !std::isnan(this->ping_->state)) {
        this->ping_->publish_state(NAN);
      }
      if (this->share_rate_ != nullptr && !std::isnan(this->share_rate_->state)) {
        this->share_rate_->publish_state(NAN);
      }
      return;
    }

    uint32_t total_hashrate = 0U;
    uint32_t total_accepted = 0U;
    uint32_t total_shares_count = 0U;
    uint32_t max_ping = 0U;
    uint32_t current_diff = 0U;

    for (uint8_t i = 0; i < SOC_CPU_CORES_NUM; i++) {
      if (this->job[i] != nullptr) {
        total_hashrate += this->job[i]->hashrate.load(std::memory_order_relaxed);
        total_accepted += this->job[i]->accepted_share_count.load(std::memory_order_relaxed);
        total_shares_count += this->job[i]->share_count.load(std::memory_order_relaxed);

        uint32_t j_ping = this->job[i]->ping.load(std::memory_order_relaxed);
        if (j_ping > max_ping)
          max_ping = j_ping;

        if (current_diff == 0U) {
          current_diff = this->job[i]->difficulty.load(std::memory_order_relaxed);
        }
      }
    }

    if (this->hashrate_ != nullptr) {
      this->hashrate_->publish_state(static_cast<float>(total_hashrate) / 1000.0f);
    }

    if (this->ping_ != nullptr) {
      this->ping_->publish_state(max_ping);
    }

    if (this->accepted_shares_ != nullptr) {
      this->accepted_shares_->publish_state(total_accepted);
    }
    if (this->total_shares_ != nullptr) {
      this->total_shares_->publish_state(total_shares_count);
    }

    if (this->difficulty_ != nullptr && this->difficulty_->state != current_diff) {
      this->difficulty_->publish_state(current_diff);
    }

    if (this->accept_rate_ != nullptr && total_shares_count > 0) {
      float a_rate = (static_cast<float>(total_accepted) / total_shares_count) * 100.0f;
      this->accept_rate_->publish_state(a_rate);
    }
    if (this->share_rate_ != nullptr) {
      float total_secs = static_cast<float>(millis()) / 1000.0f;
      if (total_secs > 0.0f) {
        float sharerate = static_cast<float>(total_shares_count) / total_secs;
        this->share_rate_->publish_state(sharerate);
      } else {
        this->share_rate_->publish_state(0);
      }
    }
#endif  // USE_SENSOR
  }
}

}  // namespace esphome::duco
