## Требования
- Windows 10/11
- Visual Studio 2022 (с C++ Desktop Development)
- CMake 3.22+ (https://cmake.org/download/)
- JUCE 7.x (https://github.com/juce-framework/JUCE/releases)


## Сборка 

### 1. Клонирование JUCE
```
git clone
```
или скачать zip с github.com/juce-framework/JUCE 

### 2. Создание build папки и настройка CMake
```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A x64
```

### 3. Сброка
```powershell
start ITSounds.sln
```
Конфигурация **Release**

### 4. Запуск exe
```
