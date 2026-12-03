#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define ESP32C3_DEFAULT_BAUD_RATE (115200)


typedef struct _ESP_NOW_MESSAGE 
{
  uint8_t id;
  float  ex,ey,ez;
  float  qw, qx, qy, qz;

} ESP_NOW_MESSAGE;

ESP_NOW_MESSAGE MessageRecieved;

void 
EspNowDataRecievedCallback( 
  const uint8_t* MacAddress, 
  const uint8_t* RecievedData, 
  size_t         DataLength 
)
{
  Serial.write( RecievedData, DataLength );
}


void 
PrintBoardMacAddress(
    void
)
{
  uint8_t BaseMac[8] = { 0 };
  esp_err_t Status   = ESP_OK;
  
  Status = esp_wifi_get_mac( WIFI_IF_STA, BaseMac );
  if( Status == ESP_OK )
  {
    Serial.printf( "%02x:%02x:%02x:%02x:%02x:%02x\n", BaseMac[0], BaseMac[1], BaseMac[2], BaseMac[3], BaseMac[4], BaseMac[5]);
  }
}

void 
setup(
void  
) 
{
  // 
  // since we are using usb cdc, this isn't actual uart style serial. but we use it anyways for cdc initialisation.
  // therefore it's not neccessary to set the buad rate, but do so just incase we decide to boot without cdc.
  //
  Serial.begin(ESP32C3_DEFAULT_BAUD_RATE);
  delay(500);

  WiFi.mode( WIFI_STA );
  
  //WiFi.STA.begin();
  //PrintBoardMacAddress();

  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_recv_cb(esp_now_recv_cb_t(EspNowDataRecievedCallback));

  // initialize digital pin as an output.
  pinMode(D10, OUTPUT);
}


void 
loop(
  void
) 
{
  digitalWrite(D10, HIGH);  
  delay(250);                      
  digitalWrite(D10, LOW);   
  delay(250);                    
}
