#include <DHT.h>

#define DHTPIN 2         
#define DHTTYPE DHT11

#define trigPin 9
#define echoPin 10
#define resetButton 7    
#define buzzerPin 6

#define greenLEDPin 3    
#define redLEDPin 4      

DHT dht(DHTPIN, DHTTYPE);

long duration;
int distance;
int count = 0;
bool personDetected = false;
bool showInfoDisplayed = false;

unsigned long lastSeenPersonTime = 0;
unsigned long presenceStartTime = 0;

bool buzzerActive = false;
unsigned long buzzerStartTime = 0;
bool inExitMode = false;

void setup() {
  Serial.begin(9600);
  dht.begin();

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
  pinMode(resetButton, INPUT_PULLUP);
  pinMode(buzzerPin, OUTPUT);

  pinMode(greenLEDPin, OUTPUT);
  pinMode(redLEDPin, OUTPUT);

  Serial.println("📊 تم تشغيل نظام العد الذكي ✅");
  Serial.println("============================");
}

void printEnvironmentData() {
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  Serial.println("============================");
  Serial.print("👤 عدد الأشخاص: ");
  Serial.println(count);

  Serial.print("🌡️ درجة الحرارة: ");
  if (isnan(temp)) Serial.println("❌ غير متوفرة");
  else {
    Serial.print(temp);
    Serial.println("°C");
  }

  Serial.print("💧 نسبة الرطوبة: ");
  if (isnan(hum)) Serial.println("❌ غير متوفرة");
  else {
    Serial.print(hum);
    Serial.println("%");
  }
  Serial.println("============================\n");
}

void loop() {
  unsigned long currentMillis = millis();

  // زر التصفير اليدوي
  static bool resetPressed = false;
  if (digitalRead(resetButton) == LOW && !resetPressed) {
    count = 0;
    Serial.println("🔄 تم تصفير العدّاد يدويًا");
    Serial.println("============================");
    Serial.println("🟢 يمكنكم الدخول الآن.");
    resetPressed = true;

    tone(buzzerPin, 1000);
    delay(300);
    noTone(buzzerPin);

    digitalWrite(greenLEDPin, LOW);
    digitalWrite(redLEDPin, LOW);

    showInfoDisplayed = false;
    lastSeenPersonTime = currentMillis;
  } else if (digitalRead(resetButton) == HIGH) {
    resetPressed = false;
  }

  // قراءة المسافة
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  duration = pulseIn(echoPin, HIGH, 3000);
  distance = duration * 0.034 / 2;

  // دخول شخص جديد

if (distance > 0 && distance < 10 && !personDetected) {
  delay(100);  // ← تأخير لمدة ثانية
  personDetected = true;
  count++;
  presenceStartTime = currentMillis;
  Serial.print("👤 تم اكتشاف شخص جديد، العدد الحالي: ");
  Serial.println(count);

  lastSeenPersonTime = currentMillis;

  if (count < 8) {
    digitalWrite(greenLEDPin, HIGH);
    digitalWrite(redLEDPin, LOW);
  } else {
    digitalWrite(greenLEDPin, LOW);
    digitalWrite(redLEDPin, HIGH);
  }

  delay(300);
  digitalWrite(greenLEDPin, LOW);
  digitalWrite(redLEDPin, LOW);

  showInfoDisplayed = false;
}


  if (distance > 20 && personDetected) {
    personDetected = false;
  }

  // عرض معلومات البيئة بعد 3 ثواني من آخر شخص
  if (!personDetected && !showInfoDisplayed && (currentMillis - lastSeenPersonTime >= 3000)) {
    printEnvironmentData();
    showInfoDisplayed = true;

    if (count < 8) {
      digitalWrite(greenLEDPin, HIGH);
      digitalWrite(redLEDPin, LOW);
    } else {
      digitalWrite(greenLEDPin, LOW);
      digitalWrite(redLEDPin, HIGH);
    }
  }

  // تصفير تلقائي إذا لا حركة و العدد أقل من 8
  if (!personDetected && showInfoDisplayed && (currentMillis - lastSeenPersonTime >= 8000) && count != 0 && count < 8) {
    Serial.println("⚠️ لا توجد حركة لمدة 5 ثوانٍ، يتم تصفير العدّاد تلقائيًا.");
    count = 0;
    tone(buzzerPin, 1000);
    delay(700);
    noTone(buzzerPin);
    digitalWrite(greenLEDPin, LOW);
    digitalWrite(redLEDPin, LOW);
    showInfoDisplayed = false;
    lastSeenPersonTime = currentMillis;
  }

  // تجاوز الحد
  if (count >= 8 && !buzzerActive) {
    Serial.println("🚨 تم الوصول إلى الحد الأقصى (8 أشخاص)!");
    tone(buzzerPin, 1000);
    buzzerStartTime = currentMillis;
    buzzerActive = true;
    digitalWrite(greenLEDPin, LOW);
    digitalWrite(redLEDPin, HIGH);
    printEnvironmentData();
    showInfoDisplayed = true;
  }

  // بعد انتهاء صوت البزر (3 ثواني)
  if (buzzerActive && currentMillis - buzzerStartTime >= 3000) {
    noTone(buzzerPin);
    buzzerActive = false;
    digitalWrite(redLEDPin, LOW);

    Serial.println("🔇 تم إيقاف التنبيه.");

    Serial.println("✅ بدء مقبة الخروج لمدة 5 ثواني...");
    Serial.println("============================");

    int initialCount = count;
    int exitedPeople = 0;
    unsigned long exitStart = millis();

    while (millis() - exitStart <= 5000) {
      digitalWrite(trigPin, LOW);
      delayMicroseconds(2);
      digitalWrite(trigPin, HIGH);
      delayMicroseconds(10);
      digitalWrite(trigPin, LOW);

      duration = pulseIn(echoPin, HIGH, 3000);
      distance = duration * 0.034 / 2;

      if (distance > 0 && distance < 10 && !personDetected) {
        personDetected = true;
        exitedPeople++;
        count--;
        if (count < 0) count = 0;

        Serial.print("⬅️ تم خروج ");
        Serial.print(exitedPeople);
        if (exitedPeople == 1) Serial.println(" شخص.");
        else if (exitedPeople == 2) Serial.println(" شخصين.");
        else Serial.println(" أشخاص.");

        delay(1000);
      }

      if (distance > 20 && personDetected) {
        personDetected = false;
      }
    }

    // بعد المراقبة
    Serial.println("============================");
    if (exitedPeople == 0) {
      Serial.println("⚠️ لم يتم رصد خروج أي شخص.");
    } else {
      Serial.print("✅ العدد النهائي بعد الخروج: ");
      Serial.println(count);
    }

    // إشارات ضوئية حسب العدد
   if (count <= 8) {
  digitalWrite(greenLEDPin, HIGH);
  digitalWrite(redLEDPin, LOW);
  Serial.println("🟢 العدد مناسب. يمكنكم الدخول.");
  delay(2000);
  digitalWrite(greenLEDPin, LOW);

  // ⚠️ إعادة ضبط العداد بعد 3 ثواني
  delay(3000);
  count = 0;
  personDetected = false;
  showInfoDisplayed = false;
  lastSeenPersonTime = millis();
  Serial.println("🔁 تم تصفير العدّاد. النظام جاهز للعدّ من جديد.");
  Serial.println("============================");
} else {
  digitalWrite(greenLEDPin, LOW);
  digitalWrite(redLEDPin, HIGH);
  inExitMode = true;  // ← تفعيل وضع الخروج

  while (count > 8) {
    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);
    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);
    digitalWrite(trigPin, LOW);

    duration = pulseIn(echoPin, HIGH, 3000);
    distance = duration * 0.034 / 2;

    if (distance > 0 && distance < 10 && !personDetected) {
      personDetected = true;
      count--;
      if (count < 0) count = 0;

      Serial.print("⬅️ تم خروج شخص. العدد الحالي: ");
      Serial.println(count);

      delay(1000); // يمنع العد المكرر
    }

    if (distance > 20 && personDetected) {
      personDetected = false;
    }
  }

  // ✅ شرط: ما يصفر إلا إذا العدد أصبح 8 أو أقل
  if (count <= 8) {
    Serial.println("✅ العدد أصبح مناسب.");
    digitalWrite(redLEDPin, LOW);
    delay(3000);
    count = 0;
    personDetected = false;
    showInfoDisplayed = false;
    lastSeenPersonTime = millis();
    inExitMode = false;
    Serial.println("🔁 تم تصفير العدّاد. النظام جاهز للعدّ من جديد.");
    Serial.println("============================");
  }
}


    Serial.println("============================");
    Serial.println("🔁 النظام جاهز لحساب الدخول من جديد.");
    showInfoDisplayed = false;
    lastSeenPersonTime = millis();
  }
}
