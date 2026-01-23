# Лабораторная работа 1.

# Настройка окружения:

### Windows
Инструкция по установке установке С++ для Windows + настройка VSCode - https://code.visualstudio.com/docs/cpp/config-mingw

Далее скачать CMake с оф сайта и установить - https://cmake.org/download/?spm=a2ty_o01.29997173.0.0.468f5171ojCWOZ

### Linux
Выполнить в терминале:
```bash
sudo apt install cmake
sudo apt install g++
sudo apt install gdb
```

# Компиляция проекта

Для Windows:
```bash
cmake -S lab1 -B lab1/build -DCMAKE_BUILD_TYPE=Debug
cmake --build lab1/build --config Debug

cmake -S lab1 -B lab1/build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build lab1/build-mingw
```

# Запуск скриптов для автообновления

Для Windows:

`lab1/scripts/build_windows.cmd`

# Лабораторная работа 2

### Сборка проекта

Для Windows:
```bash
cmake -S lab2 -B lab2/build -DCMAKE_BUILD_TYPE=Debug
cmake --build lab2/build --config Debug

cmake -S lab2 -B lab2/build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build lab2/build-mingw
```

### Запуск из корня репозитория

Для Windows (PowerShell):

`.\lab2\build-mingw\bin\bg_test.exe --timeout 10000 .\lab1\build-mingw\bin\hello_cpp.exe`

Вывод:
```bash
Started: .\lab1\build-mingw\bin\hello_cpp.exe
Hello, world!
Process exited with code 0
```

# Лабораторная работа 3

### Сборка проекта

Для Windows:
```bash
cmake -S lab2 -B lab2/build -DCMAKE_BUILD_TYPE=Debug
cmake --build lab2/build --config Debug

cmake -S lab2 -B lab2/build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build lab2/build-mingw
```

### Управление

После запуска программы (`.\lab3\build-mingw\bin\lab3_main.exe` для Windows PowerShell) программа ожидает пользовательский ввод в виде `set <number>` для установки счётчика.

# Лабораторная работа 4

### Сборка проекта

Для Windows:
```bash
cmake -S lab2 -B lab2/build -DCMAKE_BUILD_TYPE=Debug
cmake --build lab2/build --config Debug

cmake -S lab2 -B lab2/build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build lab2/build-mingw
```

### Запуск для Windows(PowerShell)

`.\lab4\build-mingw\bin\lab4_main.exe` - для реального устройства (stdin)
`.\lab4\build-mingw\bin\lab4_main.exe --simulate` - режим симуляции

# Лабораторная работа 5

### Сборка проекта

Для Windows:
```bash
cmake -S lab2 -B lab2/build -DCMAKE_BUILD_TYPE=Debug
cmake --build lab2/build --config Debug

cmake -S lab2 -B lab2/build-mingw -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build lab2/build-mingw
```

### Запуск

Для Windows(Powershell):

1. `./lab5/build-mingw/bin/lab5_main --simulate` - запуск сервера
2. Двойным щелчком мыши открыть `index.html` (фронт) в браузере.

# Лабораторная 6

### Установка зависимостей

Для Windows (MSYS64):

1. Запустить терминал Mingw64
2. Установить QT6 (`pacman -S mingw-w64-x86_64-qt6`) и QWT (`pacman -S mingw-w64-x86_64-qwt-qt6`)

### Запуск

Для Windows (PowerShell):

`./lab6/build-mingw/lab6_gui.exe` - запуск приложения

# Лабораторная работа 7

### Установка зависимостей

Для Линукс (Ubuntu 20):

1. `sudo apt install qtbase5-dev libqt5widgets5 libqt5network5 libqt5gui5 libqwt-qt5-dev libsqlite3-dev build-essential cmake` - установка QT и QWT
2. `sudo apt install ninja-build build-essential cmake` - установка Ninja
3. `sudo apt-get install -y xorg xinit` - Установка X если не установлен

### Сборка проекта

```bash
cmake -S lab7 -B lab7/build-linux -G "Ninja" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=/usr/lib/x86_64-linux-gnu/cmake/Qt5;/usr/lib/x86_64-linux-gnu/cmake/qwt"
cmake --build lab7/build-linux --config Release
```

### Настройка окружения

1. Создание пользователя
```bash
sudo adduser kiosk
sudo passwd -l kiosk
```
2. Автологин на tty1
```bash
sudo systemctl edit getty@tty1.service
[Service]
ExecStart=
ExecStart=-/sbin/agetty --autologin kiosk --noclear %I $TERM

sudo systemctl daemon-reload
sudo systemctl restart getty@tty1
```
Затем сохраняем через CTRL+x и выходим через Enter
`sudo systemctl mask getty@tty2.service getty@tty3.service getty@tty4.service getty@tty5.service getty@tty6.service` - добавляем маскировку лишних tty.
3. Настройка автозапуска
```bash
sudo -u kiosk tee /home/kiosk/.bash_profile >/dev/null <<'EOF'
if [ -z "$DISPLAY" ] && [ "$(tty)" = "/dev/tty1" ]; then
  startx -- -nocursor
fi
EOF

sudo -u kiosk tee /home/kiosk/.xinitrc >/dev/null <<'EOF'
exec /home/slava/Desktop/OS/lab7/build-linux/lab7_gui
EOF
```
4. Выдать права на проект
`sudo chown -R kiosk:kiosk /home/slava/Desktop/OS/lab7`

### Запуск и остановка киоска

1. `sudo systemctl restart getty@tty1` - запуск tty1
2. Для выхода Ctrl+Alt+F2, входим под админом, `systemctl reboot -i`
3. `sudo systemctl set-default multi-user.target` - Отключаем GUI чтобы всегда поподать на tty (наш киоск)
