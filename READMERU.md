# sprinter_unet_libs_c

Биндинги и примеры на C для поддержки сети UNET на Sprinter. Сейчас
покрывает **Solid C** (`solidc/`); будущий диалект **SDCC** (`sdcc/`, пока
не реализован — см. [sdcc/README.md](sdcc/README.md)) будет жить рядом в
этом же репозитории, а не в отдельном. Бекенд-DLL, замороженный ABI и
справочник API живут в
[sprinter_unet_libs_core](https://github.com/witchcraft2001/sprinter_unet_libs_core)
(подключается как `extern/core`).

## solidc/

- `solidc/src/UNETLD.C` + `solidc/src/UNETLDW.ASM` — порт загрузчика/
  селектора с asm (`unetld.asm`). `UNETLDW.ASM` существует специально для
  обхода того, что штатный `loaddll()` Solid C жёстко зашит на окно 3,
  которое UNET запрещает — см.
  [docs/UNETLD-CRU.md](docs/UNETLD-CRU.md), **прочитайте сначала его**:
  там описаны несколько реальных особенностей компилятора Solid C
  (незащищённый `dos.h`, хеш-таблица компилятора фиксированного размера,
  баг приведения межмодульного `extern char` в вариативных функциях,
  требование `AS.EXE` по CRLF, ...), обнаруженных и проверенных при
  разработке этого порта, которые дадут о себе знать, если вы будете его
  расширять;
- два рабочих примера (`NETINFO`, `PING`), проверенные на реальную
  компиляцию, ассемблирование и линковку настоящим инструментарием Solid C
  (см.
  [docs/UNETLD-CRU.md](docs/UNETLD-CRU.md#проверено-на-настоящем-компиляторе)).

Инструментарий: [solid_c-src](https://github.com/witchcraft2001/solid_c-src)
(`CC1.EXE`/`CC2.EXE`/`AS.EXE`/`LD.EXE`). Биндинги для asm и Pascal живут в
своих отдельных репозиториях,
[sprinter_unet_libs_asm](https://github.com/witchcraft2001/sprinter_unet_libs_asm)
и [sprinter_unet_libs_pascal](https://github.com/witchcraft2001/sprinter_unet_libs_pascal).

Вся документация ведётся на двух языках; английские версии — без суффикса
`RU`: [README.md](README.md), [docs/UNETLD-C.md](docs/UNETLD-C.md).

## Подключение как сабмодуля

```sh
git submodule add https://github.com/witchcraft2001/sprinter_unet_libs_c.git extern/unet_libs_c
```

Клонировать (или обновлять) нужно рекурсивно, чтобы подтянулся и вложенный
сабмодуль `core`:

```sh
git clone --recursive <ваш-репозиторий>
# или в уже существующем чекауте:
git submodule update --init --recursive
```

Сам libman здесь **не** вендорится и не подтягивается транзитивно —
программы на Solid C получают его из `solid_c-src/distr/LIBMAN.IRL` на
этапе линковки. Настройте свою сборку на тот путь, где в вашем проекте
лежит чекаут `solid_c-src`.

## Интеграция сборки (solidc)

```c
#include <stdio.h>
#include "UNETLD.H"

int main()
{
    unetrst();
    if (unetsel() < 0) { /* u_err установлен, u_env содержит исходное значение NET */ }
    if (unetopn(2) < 0) { /* окно 2 - см. docs/UNETLD-CRU.md */ }
    if (unetgo() < 0)   { /* NETSTART */ }
    /* ... unetcal(UNET_FN_*, &regs) ... */
    unetoff();
    return 0;
}
```

Слинкуйте вместе `UNETLD.REL`, `UNETLDW.REL`, `LIBMAN.IRL` и `CLIB.IRL`
(точный список модулей для `LD.EXE` — в `solidc/tools/build.sh`). Путь
поиска заголовков должен включать `extern/core/bindings/solidc` (для
`UNET.H`) и `solidc/include` (для `UNETLD.H`).

```sh
SOLIDC_ROOT=/путь/к/solid_c-src solidc/tools/build.sh all
```

По умолчанию предполагается, что `solid_c-src` лежит на три каталога выше
этого репозитория (точный путь по умолчанию — в самом скрипте);
переопределите `SOLIDC_ROOT`, если у вас иначе.

## Переменные среды и правила работы с памятью

Оба вопроса — свойства самого UNET ABI, а не этого репозитория — см.
[README core](https://github.com/witchcraft2001/sprinter_unet_libs_core#переменные-среды)
про правила выбора `NET` и инструменты настройки, и
[правила работы с памятью в core](https://github.com/witchcraft2001/sprinter_unet_libs_core#правила-работы-с-памятью)
про ограничения по окнам и буферам.

## Сборка и запуск примеров

```sh
make            # проверка компиляции на хосте: CC1 -> CC2 -> AS -> LD для обоих примеров
make netinfo    # или только один
```

Что именно это проверяет (компиляция/ассемблирование/линковка/чистый
запуск под тестовым харнессом Solid C) и чего не проверяет (в этом
харнессе нет UNET-бекенда, поэтому сетевые пути нужно проверять на MAME
или настоящем железе) — см.
[docs/UNETLD-CRU.md](docs/UNETLD-CRU.md#проверено-на-настоящем-компиляторе).

## Лицензия

BSD 3-Clause, см. [LICENSE](LICENSE).
