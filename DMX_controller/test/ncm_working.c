// #include "ncm.h"

// extern void artnet_parse(uint8_t *data, int len, int sock, struct sockaddr_in *source_addr);

// esp_netif_t *usb_netif = NULL;

// uint8_t tud_network_mac_address[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x00};

// static const char* descriptor_str[6] = {
//     (char[]){0x09, 0x04},      // 0: Supported language is English (0x0409)
//     "Espressif Systems",       // 1: Manufacturer
//     "USB net",                 // 2: Product
//     "123456",                  // 3: Serial
//     "Espressif CDC NCM",       // 4: NCM Interface
//     "0202846A9600"             // 5: MAC address (Matches tud_network_mac_address)
// };

// // static esp_err_t usb_transmit(void *h, void *buffer, size_t len) {
// //     if (!tud_ready() || !tud_network_can_xmit(len)) {
// //         return ESP_FAIL;
// //     }
// //     tud_network_xmit(buffer, len);
// //     return ESP_OK;
// // }

// static esp_err_t usb_transmit(void *h, void *buffer, size_t len) {
//     if (!tud_ready()) {
//         return ESP_FAIL;
//     }
    
//     // MacOS can request an IP before the USB TX FIFO is fully polled.
//     // Instead of failing immediately, wait a short time (up to 50ms)
//     uint8_t timeout = 50;
//     while (!tud_network_can_xmit(len) && timeout > 0) {
//         vTaskDelay(pdMS_TO_TICKS(1));
//         timeout--;
//     }

//     // If it's still not ready after 50ms, then we drop it.
//     if (!tud_network_can_xmit(len)) {
//         return ESP_FAIL;
//     }
    
//     tud_network_xmit(buffer, len);
//     return ESP_OK;
// }

// static void usb_free_rx(void *h, void *buffer) {
//     free(buffer);
// }

// bool tud_network_recv_cb(const uint8_t *src, uint16_t size) {
//     if (usb_netif == NULL) return false;
    
//     void *buffer = malloc(size);
//     if (buffer == NULL) return false;
    
//     memcpy(buffer, src, size);
    
//     if (esp_netif_receive(usb_netif, buffer, size, NULL) != ESP_OK) {
//         free(buffer);
//     }
    
//     tud_network_recv_renew();
//     return true;
// }

// uint16_t tud_network_xmit_cb(uint8_t *dst, void *ref, uint16_t arg) {
//     size_t len = arg;
//     memcpy(dst, ref, len);
//     return len;
// }

// static void artnet_udp_task(void *pvParameters) {
//     int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
//     if (sock < 0) {
//         ESP_LOGE("NCM", "Unable to create socket: errno %d", errno);
//         vTaskDelete(NULL);
//         return;
//     }

//     struct sockaddr_in dest_addr;
//     dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
//     dest_addr.sin_family = AF_INET;
//     dest_addr.sin_port = htons(ARTNET_PORT);

//     int err = bind(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
//     if (err < 0) {
//         ESP_LOGE("NCM", "Socket unable to bind: errno %d", errno);
//         close(sock);
//         vTaskDelete(NULL);
//         return;
//     }

//     ESP_LOGI("NCM", "Art-Net UDP Socket bound on port 6454");

//     uint8_t rx_buffer[1024];

//     while (1) {
//         struct sockaddr_in source_addr;
//         socklen_t socklen = sizeof(source_addr);
//         int len = recvfrom(sock, rx_buffer, sizeof(rx_buffer) - 1, 0, (struct sockaddr *)&source_addr, &socklen);

//         if (len < 0) {
//             vTaskDelay(pdMS_TO_TICKS(100));
//             continue;
//         } 
        
//         artnet_parse(rx_buffer, len, sock, &source_addr);
//     }

//     close(sock);
//     vTaskDelete(NULL);
// }

// void ncm_init(void) {
//     ESP_ERROR_CHECK(esp_netif_init());
//     ESP_ERROR_CHECK(esp_event_loop_create_default());

//     // Create the Native LwIP Network Interface
//     esp_netif_inherent_config_t base_cfg = ESP_NETIF_INHERENT_DEFAULT_ETH();
//     base_cfg.if_desc = "usb_ncm";
//     base_cfg.route_prio = 10;
//     base_cfg.flags = (esp_netif_flags_t)(ESP_NETIF_DHCP_SERVER | ESP_NETIF_FLAG_AUTOUP);
    
//     esp_netif_driver_ifconfig_t driver_cfg = {
//         .handle = (void *)1,
//         .transmit = usb_transmit,
//         .driver_free_rx_buffer = usb_free_rx
//     };

//     esp_netif_config_t netif_cfg = {
//         .base = &base_cfg,
//         .driver = &driver_cfg,
//         .stack = ESP_NETIF_NETSTACK_DEFAULT_ETH
//     };

//     usb_netif = esp_netif_new(&netif_cfg);
    
//     uint8_t mac[6] = {0x02, 0x02, 0x84, 0x6A, 0x96, 0x00};
//     esp_netif_set_mac(usb_netif, mac);

//     // Configure DHCP Server
//     esp_netif_dhcps_stop(usb_netif); 

//     esp_netif_ip_info_t ip_info;
//     esp_netif_set_ip4_addr(&ip_info.ip, 192, 168, 7, 1);       // ESP32 IP
//     esp_netif_set_ip4_addr(&ip_info.gw, 192, 168, 7, 1);       // Gateway
//     esp_netif_set_ip4_addr(&ip_info.netmask, 255, 255, 255, 0); // Subnet
//     esp_netif_set_ip_info(usb_netif, &ip_info);

//     esp_netif_dhcps_start(usb_netif);

//     // // Inform LwIP that the physical link is "plugged in" and ready
//     // esp_netif_action_start(usb_netif, NULL, 0, NULL);
//     // esp_netif_action_connected(usb_netif, NULL, 0, NULL);

//     // Initialize TinyUSB
//     const tinyusb_config_t tusb_cfg = { 
//         .task = {
//             .size = 4096,
//             .priority = 5
//         },

//         .descriptor = {
//             .string = descriptor_str,
//             .string_count = 6
//         }
//     };
//     ESP_ERROR_CHECK(tinyusb_driver_install(&tusb_cfg));

//     // Inform LwIP that the physical link is "plugged in" and ready
//     esp_netif_action_start(usb_netif, NULL, 0, NULL);
//     esp_netif_action_connected(usb_netif, NULL, 0, NULL);

//     ESP_LOGI("NCM", "Native LwIP Bridge Initialized. DHCP Server running.");

//     // Start UDP Listener Task
//     // TODO: move this to main with the rest of rtos stuff?
//     xTaskCreate(artnet_udp_task, "artnet_udp_task", 8192, NULL, 10, NULL);
// }