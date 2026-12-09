# בדיקת הלוגיקה במחשב

בדיקה אוטומטית של לוגיקת הקושחה, בלי חומרה. היא מקמפלת את הקבצים האמיתיים מ-`arduino/lighthouse` (`lighthouse.ino` ו-`protocol.cpp`), ומחליפה רק את שכבת החומרה (`hal`, `imu`) ואת `Serial` בגרסאות מדומות. כך אפשר לבדוק מצבים, מעברים, פקודות שגויות ותקלות במחשב.

## הרצה (Linux / macOS, או Windows עם g++)

```
cd tests/logic
g++ -std=c++17 -I. -I../../arduino/lighthouse -x c++ ../../arduino/lighthouse/lighthouse.ino -x none test.cpp mocks.cpp ../../arduino/lighthouse/protocol.cpp -o logic_test
./logic_test
```

התוצאה האחרונה צריכה להיות `0 failures`. כל שורה מתחילה ב-`PASS` או ב-`FAIL`.
