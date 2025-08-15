# --- Установка заголовочных файлов ---
INCLUDE_DIR = $$PATH_MAKETS/include/$$TARGET
headers.path = $$INCLUDE_DIR
headers.files = $$HEADERS
INSTALLS += headers


# --- Установка самой библиотеки ---
DESTDIR  = $$PATH_MAKETS/lib
target.path = $$DESTDIR
INSTALLS += target


# --- Для проверки ---
message("target.path:   $$target.path")
message("headers.path:  $$headers.path")
message("headers.files: $$headers.files")
