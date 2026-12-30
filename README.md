<div align="center">

<img src="docs/images/NeoClip.svg" width="72" alt="">

# NeoClip 1.0

**Запись экрана и мгновенный повтор для Windows**
**Screen recording and instant replay for Windows**

Включи повтор до игры. После удачного момента нажми <kbd>Alt</kbd> + <kbd>F10</kbd>.  
Клип сохранится в MP4, а повтор продолжит работать.

[Руководство](docs/guide.md) · [Сборка](#сборка) · [Проверки](TESTS.md) · [Kitxwa Studio](https://kitxwa.com/)

![Главное окно NeoClip в теме Ультрафиолет](docs/images/ultraviolet.png)

</div>

## Русский / English

Выбери язык вверху установщика или переключи **RU / EN** в настройках NeoClip. Язык меняется сразу, в том числе в панели Alt+Z. Запись и повтор продолжаются.

Select **English** in the installer or open **Settings → EN**. Use **Alt+F8** to enable instant replay and **Alt+F10** to save a clip. **Alt+F9** starts or stops recording. Press **Alt+Z** for quick controls. The offline installer includes all capture components.

## Первый клип

1. Выбери монитор или окно. Проверь звук компьютера и микрофон.
2. Нажми **Alt + F8** для фонового повтора или **Alt + F9** для обычной записи. Оба режима работают одновременно.
3. Сохрани повтор через **Alt + F10** или останови запись через **Alt + F9**. Открой вкладку **Клипы**.

По умолчанию повтор сохраняет до трёх минут. При следующем нажатии в клип попадут только новые кадры. Длительность и режим сохранения меняются в настройках.

## Управление поверх игры

<img align="right" src="docs/images/ultraviolet-panel.png" width="270" alt="Быстрая панель NeoClip">

| Клавиши | Действие |
| --- | --- |
| **Alt + Z** | Открыть или скрыть панель |
| **Alt + F8** | Переключить мгновенный повтор |
| **Alt + F10** | Сохранить повтор |
| **Alt + F9** | Начать или остановить запись |
| **Alt + M** | Переключить микрофон |
| **Alt + N** | Вернуться в главное окно |

Перетащи панель за верхний край. Она запомнит одну из девяти позиций. Крестик главного окна сворачивает NeoClip в трей. Для полного завершения выбери **Выход** в трее.

<br clear="all">

## Звук, видео и отправка

- **Захват.** Выбор окна или монитора. Аппаратное кодирование через NVIDIA NVENC, AMD AMF или Intel Quick Sync зависит от видеокарты и драйвера.
- **Звук.** Записывай микрофон и звук ПК раздельно или своди в одну дорожку. Для микрофона с одним активным каналом есть моно.
- **Клипы.** Обрежь фрагмент, подготовь вертикальную копию или скопируй файл в чат. Решение об отправке и публикации остаётся за тобой.

<details>
<summary>Посмотреть окно отправки и другие темы</summary>

![Клип и выбор площадки](docs/images/share.png)

| Закат | Северное сияние |
| --- | --- |
| ![Закат](docs/images/sunset.png) | ![Северное сияние](docs/images/aurora.png) |

</details>

## Установка на Windows x64

[Скачать для Windows x64 / Download for Windows x64](https://github.com/kitxwa/NeoClip/releases/latest/download/NeoClip_Setup.exe) · [Поддержать проект / Support the project](https://kitxwa.com/support)

Все компоненты уже в установщике. Выбери папку, отметь нужные параметры и нажми **Установить**. Интернет и отдельная установка OBS не нужны.

Перед обновлением сохрани нужный повтор и выйди через трей. В [последнем выпуске](https://github.com/kitxwa/NeoClip/releases/latest) скачай `SHA256SUMS.txt` и сравни строку для установщика с результатом `Get-FileHash .\NeoClip_Setup.exe -Algorithm SHA256` в PowerShell.

Установщик пока без подписи Windows Authenticode. При обновлении через приложение NeoClip проверяет подпись файла `stable.txt` и сверяет SHA-256 скачанного EXE.

The installer has no Windows Authenticode signature. Check its SHA-256 against `SHA256SUMS.txt` in the same release. The in-app updater verifies the signed manifest and installer hash.

## Приватность

Записи сохраняются локально. Для записи не нужен аккаунт. В режиме захвата монитора в кадр могут попасть переписки и уведомления. Проверяй содержимое перед отправкой.

Проверка обновлений обращается к kitxwa.com. Её можно выключить в **Настройки → Дополнительно → Приложение**. Она не пересылает записи. Доступность обновлений зависит от публикации подписанного манифеста на сайте.

## Сборка

Нужны Windows x64, PowerShell 7, LLVM-MinGW с C++20, компилятор .NET Framework 4.8 и распакованный [OBS Studio 31.0.1 x64](https://github.com/obsproject/obs-studio/releases/tag/31.0.1). Собирай в чистой папке.

```powershell
.\build.ps1 -Compiler 'C:\llvm-mingw\bin\clang++.exe' -ObsRoot 'C:\obs-studio'
.\tests\packaging.ps1
```

Укажи свои пути. Результат — локальная папка `dist` и установщик `NeoClip_Setup.exe`. В `dist` есть сторонние библиотеки для местного запуска. Не включай эту папку в репозиторий или релиз. [Зависимости и лицензии](THIRD-PARTY.txt) · [Тестовые сценарии](TESTS.md).

## Обратная связь

В Issues укажи версию Windows, видеокарту, режим записи, шаги и ожидаемый результат. Удали имена, личные пути, переписки и другие приватные данные из вложений.

## Лицензия

© 2026 [Kitxwa](https://kitxwa.com/). Код NeoClip распространяется по [GNU GPL версии 2 или более поздней](COPYING) (SPDX `GPL-2.0-or-later`), без гарантий. NeoClip — независимый проект на базе libobs. Сборка с FFmpeg распространяется на условиях [GPLv3](tools/notices/GPL-3.0.txt). Сторонние компоненты сохраняют свои лицензии. См. [исходники и лицензии](THIRD-PARTY.txt).
