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
