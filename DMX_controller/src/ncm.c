#include "ncm.h"

extern void artnet_parse(uint8_t *data, int len, int sock, struct sockaddr_in *source_addr);

esp_netif_t *usb_netif = NULL;

// Startup packet trace — logs the first 10 packets in each direction
// to help diagnose DHCP failures. Automatically goes quiet.
static int dbg_rx_count = 0;
static int dbg_tx_count = 0;

// The Host's MAC Address (What the Mac/Windows computer will assign to itself)
uint8_t tud_network_mac_address[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x00};

// USB Descriptors
static const char* descriptor_str[6] = {
    (char[]){0x09, 0x04},      // 0: Supported language is English (0x0409)
    "Espressif Systems",       // 1: Manufacturer
    "USB net",                 // 2: Product
    "123456",                  // 3: Serial
    "Espressif CDC NCM",       // 4: NCM Interface
    "0202846A9600"             // 5: MAC address (Matches tud_network_mac_address)
};

static esp_err_t usb_transmit(void *h, void *buffer, size_t len) {
    if (!tud_mounted()) {
        if (dbg_tx_count < 10) {
            dbg_tx_count++;
            ESP_LOGW("NCM_TX", "#%d len=%d DROPPED (not mounted)", dbg_tx_count, (int)len);
        }
        return ESP_FAIL;
    }
    
    for (int attempt = 0; attempt < 3; attempt++) {
        uint16_t timeout = 100;
        while (!tud_network_can_xmit(len) && timeout > 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
            timeout--;
        }

        if (tud_network_can_xmit(len)) {
            if (dbg_tx_count < 10) {
                dbg_tx_count++;
                uint8_t *p = (uint8_t *)buffer;
                uint16_t eth_type = (len >= 14) ? ((p[12] << 8) | p[13]) : 0;
                ESP_LOGI("NCM_TX", "#%d len=%d eth=0x%04x OK", dbg_tx_count, (int)len, eth_type);
            }
            tud_network_xmit(buffer, len);
            return ESP_OK;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
    
    ESP_LOGW("NCM", "TX failed after retries (len=%d)", (int)len);
    return ESP_FAIL;
}

static void usb_free_rx(void *h, void *buffer) {
    free(buffer);
}

bool tud_network_recv_cb(const uint8_t *src, uint16_t size) {
    if (usb_netif == NULL) {
        tud_network_recv_renew();
        return true;
    }
    
    if (size >= 14) {
        uint16_t eth_type = (src[12] << 8) | src[13];

        // Log the first 10 received packets for startup diagnostics
        if (dbg_rx_count < 10) {
            dbg_rx_count++;
            ESP_LOGI("NCM_RX", "#%d len=%d eth=0x%04x", dbg_rx_count, size, eth_type);
        }

        if (eth_type != 0x0800 && eth_type != 0x0806) {
            tud_network_recv_renew(); 
            return true;              
        }
    }

    void *buffer = malloc(size);
    if (buffer == NULL) {
        tud_network_recv_renew();
        return true;
    }
    
    memcpy(buffer, src, size);
    
    if (esp_netif_receive(usb_netif, buffer, size, NULL) != ESP_OK) {
        free(buffer);
    }
    
    tud_network_recv_renew();
    return true;
}

uint16_t tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg) {
    size_t len = arg;
    memcpy(dst, ref, len);
    return len;
}

// Track whether computer has obtained a DHCP lease
static volatile bool dhcp_lease_assigned = false;

// Called by the ESP event loop when the DHCP server assigns a lease
static void dhcp_event_handler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data) {
    dhcp_lease_assigned = true;
    gpio_set_level(GPIO_NUM_13, 1);
    ESP_LOGI("NCM", "DHCP lease assigned — status LED ON");
}

static void artnet_udp_task(void *pvParameters) {
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (sock < 0) {
        ESP_LOGE("NCM", "Unable to create socket: errno %d", errno);
        vTaskDelete(NULL);
        return;
    }

    struct sockaddr_in dest_addr;
    dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(ARTNET_PORT);

    int err = bind(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    if (err < 0) {
        ESP_LOGE("NCM", "Socket unable to bind: errno %d", errno);
        close(sock);
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI("NCM", "Art-Net UDP Socket bound on port 6454");

    uint8_t rx_buffer[1024];

    while (1) {
        struct sockaddr_in source_addr;
        socklen_t socklen = sizeof(source_addr);
        int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0, (struct sockaddr *)&source_addr, &socklen);

        if (len < 0) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        } 
        
        artnet_parse(rx_buffer, len, sock, &source_addr);
    }

    close(sock);
    vTaskDelete(NULL);
}

void ncm_init(void) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Register for DHCP lease events so we can light the status LED
    esp_event_handler_register(IP_EVENT, IP_EVENT_ASSIGNED_IP_TO_CLIENT,
                               &dhcp_event_handler, NULL);

    esp_netif_inherent_config_t base_cfg = ESP_NETIF_INHERENT_DEFAULT_ETH();
    base_cfg.if_desc = "usb_ncm";
    base_cfg.route_prio = 10;
    base_cfg.flags = (esp_netif_flags_t)(ESP_NETIF_DHCP_SERVER | ESP_NETIF_FLAG_AUTOUP);
    
    uint8_t esp_mac[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x01}; 
    memcpy(base_cfg.mac, esp_mac, 6);
    
    esp_netif_driver_ifconfig_t driver_cfg = {
        .handle = (void *)1,
        .transmit = usb_transmit,
        .driver_free_rx_buffer = usb_free_rx
    };

    esp_netif_config_t netif_cfg = {
        .base = &base_cfg,
        .driver = &driver_cfg,
        .stack = ESP_NETIF_NETSTACK_DEFAULT_ETH
    };

    usb_netif = esp_netif_new(&netif_cfg);
    
    // Verify it actually worked
    uint8_t actual_mac[6];
    esp_netif_get_mac(usb_netif, actual_mac);
    ESP_LOGI("NCM", "Verified LwIP MAC is: %02X:%02X:%02X:%02X:%02X:%02X", 
             actual_mac[0], actual_mac[1], actual_mac[2], 
             actual_mac[3], actual_mac[4], actual_mac[5]);

    // Configure DHCP Server
    esp_netif_dhcps_stop(usb_netif); 

    esp_netif_ip_info_t ip_info;
    esp_netif_set_ip4_addr(&ip_info.ip, 192, 168, 7, 1);       
    esp_netif_set_ip4_addr(&ip_info.gw, 192, 168, 7, 1);       
    esp_netif_set_ip4_addr(&ip_info.netmask, 255, 255, 255, 0); 
    esp_netif_set_ip_info(usb_netif, &ip_info);

    esp_netif_dhcps_start(usb_netif);

    // Bring LwIP fully online BEFORE USB enumeration begins.
    esp_netif_action_start(usb_netif, NULL, 0, NULL);
    esp_netif_action_connected(usb_netif, NULL, 0, NULL);

    // Initialize TinyUSB — USB enumeration begins here.
    const tinyusb_config_t tusb_cfg = { 
        .task = {
            .size = 4096,
            .priority = 5
        },
        .descriptor = {
            .string = descriptor_str,
            .string_count = 6
        }
    };
    ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));

    // Wait for the host to finish USB enumeration.
    ESP_LOGI("NCM", "Waiting for USB host to mount...");
    int mount_timeout_ms = 2000;
    while (!tud_mounted() && mount_timeout_ms > 0) {
        vTaskDelay(pdMS_TO_TICKS(10));
        mount_timeout_ms -= 10;
    }

    if (tud_mounted()) {
        ESP_LOGI("NCM", "USB mounted.");
    } else {
        ESP_LOGW("NCM", "USB mount timeout — proceeding anyway.");
    }

    ESP_LOGI("NCM", "Native LwIP Bridge Initialized. DHCP Server running.");

    xTaskCreate(artnet_udp_task, "artnet_udp_task", 8192, NULL, 10, NULL);

    // Retry DHCP in case of failure (up to 5 times)
    for (int retry = 0; retry < 5 && !dhcp_lease_assigned; retry++) {
        vTaskDelay(pdMS_TO_TICKS(2000));
        if (!dhcp_lease_assigned) {
            ESP_LOGW("NCM", "No DHCP lease — USB soft-reconnect (%d/5)", retry + 1);
            dbg_rx_count = 0;  // Reset packet trace for the new attempt
            dbg_tx_count = 0;
            tud_disconnect();
            vTaskDelay(pdMS_TO_TICKS(300));
            tud_connect();
            // Wait for the host to re-enumerate
            int mt = 2000;
            while (!tud_mounted() && mt > 0) {
                vTaskDelay(pdMS_TO_TICKS(10));
                mt -= 10;
            }
            if (tud_mounted()) {
                ESP_LOGI("NCM", "USB re-mounted after soft-reconnect.");
            } else {
                ESP_LOGW("NCM", "USB re-mount timeout.");
            }
        }
    }
}