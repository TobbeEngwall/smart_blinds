#include <test_utils.h>

void print_tot_status() {
  int Pos;
  int Speed;
  int Load;
  int Voltage;
  int Temper;
  int Move;
  int Current;

  Pos = sms_sts.ReadPos(1);  // Get position feedback
  if(Pos!=-1){
    Serial.print("Servo position:");
    Serial.println(Pos, DEC);
  }else{
    Serial.println("read position err");
  }
  
  Voltage = sms_sts.ReadVoltage(1);   //Get voltage feedback
  if(Voltage!=-1){
	Serial.print("Servo Voltage:");
    Serial.println(Voltage, DEC);
  }else{
    Serial.println("read Voltage err");
  }
  
  Temper = sms_sts.ReadTemper(1);   // Get temperature feedback
  if(Temper!=-1){
    Serial.print("Servo temperature:");
    Serial.println(Temper, DEC);
  }else{
    Serial.println("read temperature err");
  }

  Speed = sms_sts.ReadSpeed(1);   // Get speed feedback
  if(Speed!=-1){
    Serial.print("Servo Speed:");
    Serial.println(Speed, DEC);
  }else{
    Serial.println("read Speed err");
  }
  
  Load = sms_sts.ReadLoad(1);   // Get load feedback
  if(Load!=-1){
    Serial.print("Servo Load:");
    Serial.println(Load, DEC);
  }else{
    Serial.println("read Load err");
  }
  
  Current = sms_sts.ReadCurrent(1);   // Get current feedback
  if(Current!=-1){
    Serial.print("Servo Current:");
    Serial.println(Current, DEC);
  }else{
    Serial.println("read Current err");
  }

  Move = sms_sts.ReadMove(1);   // Getting movement feedback
  if(Move!=-1){
    Serial.print("Servo Move:");
    Serial.println(Move, DEC);
  }else{
    Serial.println("read Move err");
  }

  Serial.println();
}


void print_bar(FeedbackType print) {
  const int BAR_WIDTH = 40;
  int value = -1;
  int max_value = 1;
  const char* label = "";

  switch (print) {
    case POSITION:
      value = sms_sts.ReadPos(ID);
      max_value = 4095;
      label = "Position";
      break;

    case SPEED:
      value = abs(sms_sts.ReadSpeed(ID));
      max_value = 4095;
      label = "Speed";
      break;

    case LOAD:
      value = abs(sms_sts.ReadLoad(ID));
      max_value = 1000;
      label = "Load";
      break;

    case VOLTAGE:
      value = sms_sts.ReadVoltage(ID);
      max_value = 126;  // 12.6 V
      label = "Voltage";
      break;

    case TEMPERATURE:
      value = sms_sts.ReadTemper(ID);
      max_value = 100;
      label = "Temperature";
      break;

    case MOVING:
      value = sms_sts.ReadMove(ID);
      max_value = 1;
      label = "Moving";
      break;

    case CURRENT:
      value = abs(sms_sts.ReadCurrent(ID));
      max_value = 24; // Ändra om värdet inte anges i mA
      label = "Current";
      break;

    case MODE:
      value = sms_sts.ReadMode(ID);
      max_value = 3;
      label = "Mode";
      break;
  }

  if (value == -1) {
    Serial.println("Feedback error");
    return;
  }

  value = constrain(value, 0, max_value);

  int percent = map(value, 0, max_value, 0, 100);
  int filled = map(value, 0, max_value, 0, BAR_WIDTH);

  Serial.print(label);
  Serial.print(" [");

  for (int i = 0; i < BAR_WIDTH; i++) {
    Serial.print(i < filled ? '#' : '-');
  }

  Serial.print("] ");
  Serial.print(percent);
  Serial.println("%");
}