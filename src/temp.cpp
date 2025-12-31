#include <cstdio>
#include <defines.h>
#include <temp.h>

int displayTempHumid(float temp, float humidity, float temp_f)
{
    char t_buf[10] = "";
    char h_buf[10] = "";

    if (isnan(humidity) || isnan(temp) || isnan(temp_f)) {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Failed DHT");
        return DHT_ERR;
    }

    snprintf(t_buf, sizeof(t_buf), " %dC/%dF", (int)temp, (int)int(temp_f));
    snprintf(h_buf, sizeof(h_buf), " %d%%", (int)humidity);

    lcd.setCursor(0, 0);
    lcd.print(char(1));
    lcd.print(t_buf);
    lcd.setCursor(0, 1);
    lcd.print(char(2));
    lcd.print(h_buf);
    return DHT_UP;
}
