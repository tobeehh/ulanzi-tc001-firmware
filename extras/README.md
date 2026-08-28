# extras

## `busy.ax`

Eine Berry-App für **AWTRIX NG** — nicht für diese Firmware. Sie entstand vor
dem Firmware-Projekt und bildet die [Busy Bar](https://busy.app) nach: vier
Status-Modi (frei / busy / call / fokus), die ausschließlich über die drei
Gerätetasten bedient werden, mit Animationen, die von der jeweiligen Taste
ausgehen.

Interessant ist daran vor allem die Einmessfunktion: eine Leuchtspalte wandert
über das Panel, man drückt die Taste, wenn sie darunter steht, und die App
kennt danach die Pixelspalte der Taste. So sind die Werte **11 / 16 / 20**
entstanden, die diese Firmware in `Buttons::COLUMN` verwendet — physische Maße
der TC001 sind nirgends dokumentiert und aus Produktfotos wegen der Perspektive
nicht abzuleiten.

Installation auf einem Gerät mit AWTRIX NG:

```bash
curl -X PUT "http://<ip>/api/v1/apps/script/Busy" \
     -H 'Content-Type: text/plain' --data-binary @busy.ax
```
