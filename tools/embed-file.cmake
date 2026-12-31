# Turns one binary file into a C array: cmake -DIN=file -DNAME=symbol -DOUT=out.cpp -P tools/embed-file.cmake
file(READ ${IN} H HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," H "${H}")
file(WRITE ${OUT} "#include <cstddef>\nextern const unsigned char ${NAME}[]; extern const size_t ${NAME}_size;\nconst unsigned char ${NAME}[] = {${H}};\nconst size_t ${NAME}_size = sizeof(${NAME});\n")
