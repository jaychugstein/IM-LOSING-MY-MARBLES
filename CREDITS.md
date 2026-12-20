# Credits

I'M LOSING MY MARBLES was made by Jay Chugstein for the POOM handheld. Its code is under the MIT licence (see `LICENSE`). Its levels, marble drawings, letters and sounds were made for this game. It's inspired by the classic wooden tilting labyrinth game, and by real marbles.

## What it's built on

The game is built inside the POOM firmware and uses these parts of it. None of their code is copied into its files.

| Part | By | Licence | What it's used for |
| --- | --- | --- | --- |
| [POOM firmware](https://github.com/The-POOM/the_poom): board, button, I2C, buzzer and WS2812 light drivers | THE POOM | MIT | buttons, screen, motion chip, sound, lights |
| POOM modules `poom_imu_stream`, `poom_led_rainbow`, `poom_sbus`, `poom_arduboy_display` | THE POOM | part of the POOM firmware | waking the motion chip, sharing the lights and screen, button messages |
| [ESP-IDF](https://github.com/espressif/esp-idf) (with FreeRTOS and NVS) | Espressif Systems | Apache-2.0 (FreeRTOS: MIT) | the framework the firmware runs on, and saving your progress |

## Where the marble facts came from

[Wikipedia](https://en.wikipedia.org/wiki/Marble_(toy)), [Marble Collecting](https://www.marblecollecting.com/marble-reference/online-marble-id-guide/akro-agate-co/), [Collectors Weekly](https://www.collectorsweekly.com/art-glass/marbles), [iMarbles](https://imarbles.com/kindsofmarbles.php) and [LoveToKnow](https://www.lovetoknow.com/home/antiques-collectibles/collector-marbles).
