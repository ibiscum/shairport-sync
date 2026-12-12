#ifndef MQTT_H
#define MQTT_H
<<<<<<< HEAD

#include <stdint.h>
#include "rtsp.h"

=======
#include <stdint.h>

>>>>>>> mikebrady-development
#ifdef CONFIG_MQTT
#include <mosquitto.h>
#else
struct mosquitto;
<<<<<<< HEAD
#endif

int initialise_mqtt(void);
void mqtt_process_metadata(uint32_t type, uint32_t code, const char *data, uint32_t length);
void mqtt_publish(const char *topic, const char *data, uint32_t length);
=======
struct mosquitto_message;
#endif

int initialise_mqtt();
void mqtt_process_metadata(uint32_t type, uint32_t code, char *data, uint32_t length);
void mqtt_publish(char *topic, char *data, uint32_t length);
void mqtt_setup();
void send_autodiscovery_messages(struct mosquitto *mosq);
void on_connect(struct mosquitto *mosq, void *userdata, int rc);
void on_disconnect(struct mosquitto *mosq, void *userdata, int rc);
void on_message(struct mosquitto *mosq, void *userdata, const struct mosquitto_message *msg);
void _cb_log(struct mosquitto *mosq, void *userdata, int level, const char *str);
>>>>>>> mikebrady-development

void metadata_mqtt_queue_init();
void metadata_mqtt_queue_stop();
int send_metadata_to_mqtt_queue(const uint32_t type, const uint32_t code, const char *data,
                                const uint32_t length, rtsp_message *carrier, int block);

#endif // MQTT_H
