Как скомпилировать libcoro_test.c
из папки 1
    gcc -Wextra -Werror -Wall -Wno-gnu-folding-constant -I../utils -I. \
    libcoro.c libcoro_test.c ../utils/unit.c \
    -o libcoro_test

позже запускаем
    ./libcoro_test 