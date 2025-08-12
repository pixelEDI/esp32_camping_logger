const int cs_pin = 20;
const int gate_pin = 21;
const int bat_pin = A0;
// const char *filename = "/ahu.csv";
char filename[32];
const char *bootcnt_filename = "/bootcount.txt";

float minTemp = 1000.0, maxTemp = -1000.0;
float minHum = 1000.0, maxHum = -1000.0;

int readBootCount();
void writeBootCount(int count);
void incrementBootCount();
void checkSDCard();

void analyzeCSV() {
  File file = SD.open(filename);
  if (!file) {
    Serial.println("Failed to open file for analysis");
    return;
  }

  bool firstLine = true;

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();
    if (line.length() == 0)
      continue;

    if (firstLine) {
      firstLine = false;
      continue; // Header überspringen
    }

    int commaIndex = line.indexOf(',');
    if (commaIndex == -1)
      continue;

    float temp = line.substring(0, commaIndex).toFloat();
    float hum = line.substring(commaIndex + 1).toFloat();

    if (temp < minTemp)
      minTemp = temp;
    if (temp > maxTemp)
      maxTemp = temp;
    if (hum < minHum)
      minHum = hum;
    if (hum > maxHum)
      maxHum = hum;
  }

  file.close();
}

void readFile(fs::FS &fs, const char *path) {
  Serial.printf("Reading file: %s\n", path);
  File file = fs.open(path);
  if (!file) {
    Serial.println("Failed to open file for reading");
    return;
  }
  Serial.print("Read from file: ");
  while (file.available()) {
    Serial.write(file.read());
  }
  file.close();
}

void writeFile(fs::FS &fs, const char *path, const char *message) {
  Serial.printf("Writing file: %s\n", path);
  File file = fs.open(path, FILE_WRITE);
  if (!file) {
    Serial.println("Failed to open file for writing");
    return;
  }
  if (file.print(message)) {
    Serial.println("File written");
  } else {
    Serial.println("Write failed");
  }
  file.close();
}

void appendFile(fs::FS &fs, const char *path, const char *message) {
  Serial.printf("Appending to file: %s\n", path);
  File file = fs.open(path, FILE_APPEND);
  if (!file) {
    Serial.println("Failed to open file for appending");
    return;
  }
  if (file.print(message)) {
    Serial.println("Message appended");
  } else {
    Serial.println("Append failed");
  }
  file.close();
}

void checkSDCard() {
  if (!SD.begin(cs_pin)) {
    Serial.println("Card Mount Failed");
    return;
  }

  int bc = readBootCount();

  snprintf(filename, sizeof(filename), "/camping_log_%05d.csv", bc);

  if (!SD.exists(filename)) {
    writeFile(SD, filename, "temp,hum,bat_vcc\n");
  }
}

void incrementBootCount() {
  int bc = readBootCount();
  bc++;
  writeBootCount(bc);
}

int readBootCount() {
  if (!SD.exists(bootcnt_filename))
    return 0;
  File file = SD.open(bootcnt_filename);
  if (!file)
    return 0;
  int count = file.parseInt();
  file.close();
  return count;
}

void writeBootCount(int count) {
  File file = SD.open(bootcnt_filename, FILE_WRITE);
  if (!file)
    return;
  file.printf("%d", count);
  file.close();
}
