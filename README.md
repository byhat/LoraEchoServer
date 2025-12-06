# LoRa Echo Server  
Echo-сервер для USB-модуля E22-400T22U на базе библиотеки **LoRaCore**

Принимает LoRa-пакеты и отправляет их обратно.  
Поддерживает фрагментацию, CRC8, ACK и повторные отправки (до 5×).

Требуется подключённый Ebyte E22-400T22U (UART-to-USB, чип CH340/CP210x).

Остановка: `Ctrl+C` (корректное завершение).

## Сборка

Требования:
- CMake ≥ 3.19
- Qt6 (Core + SerialPort)

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

## Автозагрузка
По умолчанию предполагается, что будет разворачиваться на orange pi
Для того чтобы добавить в автозагрузку, нужно выполнить следующие команды:
```bash
sudo cp ./tools/loracmd.service /etc/systemd/system/
```
```bash
sudo systemctl daemon-reload
sudo systemctl enable loracmd.service
sudo systemctl start loracmd.service
```
Посмотреть логи
```bash
sudo journalctl -u myapp.service -f
```
