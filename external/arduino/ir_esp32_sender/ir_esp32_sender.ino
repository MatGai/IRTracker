#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BNO055.h>
#include <utility/imumaths.h>
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#define BNO055_SAMPLERATE_DELAY_MS (100)

#define ESP32S3_DEFAULT_BAUD_RATE (115200)

#ifndef LED_BUILTIN
static const uint8_t LED_BUILTIN = 21;
#define LED_BUILTIN (LED_BUILTIN)
#endif

#define ESP32S3_I2C_SDA (5)
#define ESP32S3_I2C_SCL (6)

Adafruit_BNO055 Bno = Adafruit_BNO055(-1, 0x28, &Wire);


esp_now_peer_info_t EspNowRecieverPeerInfo;

const uint8_t RECIEVER_MAC_ADDRESS[] = { 0x80, 0xF1, 0xB2, 0x61, 0xA1, 0xCC }; 

typedef struct _ESP_NOW_MESSAGE 
{
    float  ex,ey,ez;
    float  qw, qx, qy, qz;

} ESP_NOW_MESSAGE;

ESP_NOW_MESSAGE MessageToSend;

void
EspNowDataSentCallback( 
  const uint8_t* MacAddress, 
  esp_now_send_status_t Status
)
{
  //Serial.print("\r\nLast send status:\t");
  //Serial.println(Status == ESP_NOW_SEND_SUCCESS ? "Success" : "Failed");
}

void 
FindI2cAddress(
  void
) 
{
  return;
}

void 
PrintBoardMacAddress(
  void
) 
{
  uint8_t BaseMac[8] = { 0 };
  esp_err_t Status = ESP_OK;

  Status = esp_wifi_get_mac(WIFI_IF_STA, BaseMac);
  if (Status == ESP_OK) 
  {
    Serial.printf("%02x:%02x:%02x:%02x:%02x:%02x\n", BaseMac[0], BaseMac[1], BaseMac[2], BaseMac[3], BaseMac[4], BaseMac[5]);
  }
}

bool 
ConfigAndSetupEspNow(
  void
)
{
  esp_err_t EspNowStatus = esp_now_init();
  if ( EspNowStatus != ESP_OK )
  {
    Serial.print("ESP NOW error:\t");
    goto failed;
  }

  //  
  // Register a callback when data is being sent for tracking status
  // 

  EspNowStatus = esp_now_register_send_cb( esp_now_send_cb_t( EspNowDataSentCallback ) );
  if( EspNowStatus != ESP_OK )
  {
    Serial.print("ESP NOW callback error:\t");
    goto failed;
  }

  //
  // config the esp now peer structure
  //

  memcpy( EspNowRecieverPeerInfo.peer_addr, RECIEVER_MAC_ADDRESS, ESP_NOW_ETH_ALEN );
  if ( memcmp( EspNowRecieverPeerInfo.peer_addr, RECIEVER_MAC_ADDRESS, ESP_NOW_ETH_ALEN ) != 0 )
  {
    Serial.print("Could not set ESP NOW peer mac address\n");
    return false;
  }

  EspNowRecieverPeerInfo.channel = 0;
  EspNowRecieverPeerInfo.encrypt = false;

  EspNowStatus = esp_now_add_peer( &EspNowRecieverPeerInfo );
  if ( EspNowStatus != ESP_OK )
  {
    Serial.print("ESP NOW peer configing error:\t");
    goto failed;
  }

  return true;

failed: 
  Serial.println( EspNowStatus );
  return false;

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
  Serial.begin(ESP32S3_DEFAULT_BAUD_RATE);
  delay(500);

  WiFi.mode(WIFI_STA);

  // PrintBoardMacAddress();

  ConfigAndSetupEspNow();

  pinMode(LED_BUILTIN, OUTPUT);

  //Wire.begin( ESP32S3_I2C_SDA, ESP32S3_I2C_SCL );

  FindI2cAddress();

  if ( !Bno.begin() ) 
  {
    Serial.print("No BNO055 detected, check I2C address.");
    while (1);
  }

  //
  // Need to force delay for BNO055 bring up, apparently takes around ~250ms but used 1s to be safe
  //
  delay(1000);

  int8_t Temp = Bno.getTemp();
  Serial.print("Current Temperature: ");
  Serial.print(Temp);
  Serial.println(" C");
  Serial.println("");

  Bno.setExtCrystalUse(true);

  Serial.println("Calibration status values: 0=uncalibrated, 3=fully calibrated");

  analogWrite(D10, 20);
}

void 
loop(
  void
) 
{
  // Possible vector values can be:
  // - VECTOR_ACCELEROMETER - m/s^2
  // - VECTOR_MAGNETOMETER  - uT
  // - VECTOR_GYROSCOPE     - rad/s
  // - VECTOR_EULER         - degrees
  // - VECTOR_LINEARACCEL   - m/s^2
  // - VECTOR_GRAVITY       - m/s^2
  imu::Vector<3> euler = Bno.getVector(Adafruit_BNO055::VECTOR_EULER);

  double EulerX = euler.x();
  double EulerY = euler.y();
  double EulerZ = euler.z();

  /* Display the floating point data */
  Serial.print("X: ");
  Serial.print(EulerX);
  Serial.print(" Y: ");
  Serial.print(EulerY);
  Serial.print(" Z: ");
  Serial.print(EulerZ);
  Serial.print("\t\t");

  MessageToSend.ex = (float)EulerX;
  MessageToSend.ey = (float)EulerY;
  MessageToSend.ez = (float)EulerZ;

  // Quaternion data
  imu::Quaternion quat = Bno.getQuat();

  double QuatW = quat.w();
  double QuatX = quat.x();
  double QuatY = quat.y();
  double QuatZ = quat.z();

  Serial.print("qW: ");
  Serial.print(QuatW, 4);
  Serial.print(" qX: ");
  Serial.print(QuatX, 4);
  Serial.print(" qY: ");
  Serial.print(QuatY, 4);
  Serial.print(" qZ: ");
  Serial.print(QuatZ, 4);
  Serial.print("\t\t");

  MessageToSend.qw = (float)QuatW;
  MessageToSend.qx = (float)QuatX;
  MessageToSend.qy = (float)QuatY;
  MessageToSend.qz = (float)QuatZ;
  
  /* Display calibration status for each sensor. */
  uint8_t system, gyro, accel, mag = 0;
  Bno.getCalibration(&system, &gyro, &accel, &mag);
  Serial.print("CALIBRATION: Sys=");
  Serial.print(system, DEC);
  Serial.print(" Gyro=");
  Serial.print(gyro, DEC);
  Serial.print(" Accel=");
  Serial.print(accel, DEC);
  Serial.print(" Mag=");
  Serial.print(mag, DEC);

  esp_err_t EspNowSendStatus = esp_now_send( RECIEVER_MAC_ADDRESS, (uint8_t*)&MessageToSend, sizeof( MessageToSend ) );
  if ( EspNowSendStatus == ESP_OK )
  {
    Serial.println("\tSent with success");
  }
  else 
  {
    Serial.println("\tError sending the data");
  }

  delay(BNO055_SAMPLERATE_DELAY_MS);
}
