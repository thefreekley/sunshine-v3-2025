// Визначаємо структуру перед використанням
struct Triple {
  uint8_t a;
  uint8_t b;
  uint8_t c;
};

// Функція повертає комбінацію для індексу 0..124
Triple getCombination(int index) {
  if (index < 0) index = 0;
  if (index > 124) index = 124; // 125 комбінацій: 0..124

  Triple t;
  t.a = index / 25 + 1;        // 0..4 -> +1 => 1..5
  t.b = (index / 5) % 5 + 1;   // 0..24/5 -> 0..4 -> +1 => 1..5
  t.c = index % 5 + 1;         // 0..4 -> +1 => 1..5
  return t;
}

void setup() {
  Serial.begin(9600);
  // Демонстрація: виведемо декілька прикладів
  for (int i = 0; i < 125; i++) {
    Triple tr = getCombination(i);
    Serial.print(i);
    Serial.print(": ");
    Serial.print(tr.a);
    Serial.print(", ");
    Serial.print(tr.b);
    Serial.print(", ");
    Serial.println(tr.c);
    delay(10);
  }
}

void loop() {
  // нічого
}
