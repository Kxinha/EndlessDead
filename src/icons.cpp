#include "icons.h"
#include "condition.h"
#include "itemui.h"
#include <cstring>

namespace {
struct Stroke { // In a square of 32 units.
    char shape; // b: box x y w h, l: line x y x y thickness, c: circle x y radius, d: upper half of a circle.
    float a, b, c, d, e;
    Color color;
};
struct Drawing {
    const char *id;
    std::vector<Stroke> strokes;
};
constexpr Color steel{168, 178, 188, 255}, dark{70, 76, 84, 255}, wood{170, 116, 66, 255}, red{196, 60, 50, 255},
    white{226, 228, 224, 255}, denim{70, 98, 148, 255}, leather{120, 80, 48, 255}, olive{104, 124, 76, 255},
    moss{76, 94, 56, 255}, yellow{224, 184, 64, 255}, water{110, 176, 220, 255}, black{34, 36, 40, 255};
// One line per item of items.cpp. An item without a drawing shows the colour of its category.
const std::vector<Drawing> &drawings() {
    static const std::vector<Drawing> all = {
        {"#corpo", {{'c', 16, 8, 4.5f, 0, 0, white}, {'b', 10, 13, 12, 10, 0, white}, {'l', 9, 14, 6, 23, 3, white}, {'l', 23, 14, 26, 23, 3, white}, {'b', 11, 22, 4.5f, 8, 0, white}, {'b', 16.5f, 22, 4.5f, 8, 0, white}}},
        {"#chao", {{'b', 3, 12, 12, 8, 0, {92, 100, 104, 255}}, {'b', 17, 12, 12, 8, 0, {74, 82, 86, 255}}, {'b', 3, 22, 12, 7, 0, {74, 82, 86, 255}}, {'b', 17, 22, 12, 7, 0, {92, 100, 104, 255}}, {'l', 16, 2, 16, 8, 2, white}, {'l', 12.5f, 5, 16, 9, 2, white}, {'l', 19.5f, 5, 16, 9, 2, white}}},
        {"#movel", {{'b', 5, 3, 22, 25, 0, leather}, {'b', 7, 5, 8.5f, 21, 0, wood}, {'b', 16.5f, 5, 8.5f, 21, 0, wood}, {'c', 14, 16, 1.2f, 0, 0, white}, {'c', 18, 16, 1.2f, 0, 0, white}, {'b', 7, 28, 3, 2, 0, leather}, {'b', 22, 28, 3, 2, 0, leather}}},
        {"#mao", {{'b', 10, 14, 12, 13, 0, white}, {'l', 11.5f, 15, 11.5f, 7, 2.6f, white}, {'l', 14.5f, 15, 14.5f, 4, 2.6f, white}, {'l', 17.5f, 15, 17.5f, 4, 2.6f, white}, {'l', 20.5f, 15, 20.5f, 6, 2.6f, white}, {'l', 22, 22, 26, 14, 3, white}}},
        {"#luva", {{'b', 9, 12, 12, 11, 0, white}, {'l', 10.5f, 13, 10.5f, 6, 3, white}, {'l', 15, 13, 15, 4, 3.4f, white}, {'l', 19.5f, 13, 19.5f, 6, 3, white}, {'l', 20, 20, 26, 13, 4, white}, {'b', 8, 24, 14, 5, 0, dark}}},
        {"#capacete", {{'d', 16, 19, 11.5f, 0, 0, white}, {'b', 3, 19, 26, 3, 0, steel}, {'l', 8, 22, 12, 28, 1.5f, dark}, {'l', 24, 22, 20, 28, 1.5f, dark}}},
        {"#touca", {{'d', 16, 19, 10, 0, 0, white}, {'b', 5, 19, 22, 6, 0, steel}}},
        {"#visao", {{'b', 14, 4, 4, 10, 0, steel}, {'b', 7, 11, 18, 4, 0, white}, {'c', 10.5f, 19, 5.5f, 0, 0, white}, {'c', 21.5f, 19, 5.5f, 0, 0, white}, {'c', 10.5f, 19, 3, 0, 0, dark}, {'c', 21.5f, 19, 3, 0, 0, dark}}},
        {"#oculos", {{'c', 9.5f, 17, 6, 0, 0, white}, {'c', 22.5f, 17, 6, 0, 0, white}, {'c', 9.5f, 17, 4, 0, 0, dark}, {'c', 22.5f, 17, 4, 0, 0, dark}, {'b', 14, 15, 4, 2, 0, white}}},
        {"#mascara", {{'b', 8, 10, 16, 13, 0, white}, {'l', 3, 9, 9, 12, 1.5f, steel}, {'l', 29, 9, 23, 12, 1.5f, steel}, {'l', 10, 14, 22, 14, 1, dark}, {'l', 10, 18, 22, 18, 1, dark}}},
        {"#colar", {{'l', 7, 5, 16, 20, 1.8f, white}, {'l', 25, 5, 16, 20, 1.8f, white}, {'c', 16, 22, 4, 0, 0, white}}},
        {"#regata", {{'b', 9, 11, 14, 17, 0, white}, {'l', 11, 12, 11, 4, 3, white}, {'l', 21, 12, 21, 4, 3, white}}},
        {"#colete", {{'b', 8, 10, 16, 17, 0, white}, {'l', 10.5f, 11, 10.5f, 4, 4, white}, {'l', 21.5f, 11, 21.5f, 4, 4, white}, {'b', 15.5f, 10, 1, 17, 0, dark}, {'b', 9.5f, 19, 5, 6, 0, steel}, {'b', 17.5f, 19, 5, 6, 0, steel}}},
        {"#bolso", {{'b', 8, 10, 16, 16, 0, white}, {'b', 7, 8, 18, 6, 0, steel}, {'b', 14.5f, 12, 3, 4, 0, dark}}},
        {"#calca_baixo", {{'b', 8, 7, 16, 8, 0, white}, {'l', 12, 13, 11, 23, 7, white}, {'l', 20, 13, 21, 23, 7, white}}},
        {"#meia", {{'l', 14, 4, 14, 21, 8, white}, {'l', 12, 23, 24, 25, 7, white}, {'b', 10, 4, 8, 3, 0, steel}}},
        {"#fone", {{'d', 16, 17, 11, 0, 0, white}, {'d', 16, 17, 8.5f, 0, 0, black}, {'b', 3, 16, 7, 10, 0, white}, {'b', 22, 16, 7, 10, 0, white}}},
        {"#goggles", {{'b', 4, 11, 24, 11, 0, white}, {'b', 6, 13, 9, 7, 0, dark}, {'b', 17, 13, 9, 7, 0, dark}, {'l', 1, 16, 4, 16, 2.5f, steel}, {'l', 28, 16, 31, 16, 2.5f, steel}}},
        {"#rosto", {{'c', 16, 15, 11, 0, 0, white}, {'b', 9, 12, 14, 5, 0, dark}, {'b', 5, 22, 22, 8, 0, white}}},
        {"#gorjal", {{'b', 7, 9, 18, 6, 0, white}, {'b', 5, 15, 22, 6, 0, white}, {'b', 3, 21, 26, 6, 0, white}, {'l', 6, 15, 26, 15, 1, dark}, {'l', 4, 21, 28, 21, 1, dark}}},
        {"#carregador", {{'b', 6, 9, 9, 17, 0, white}, {'b', 17, 9, 9, 17, 0, white}, {'b', 6, 7, 9, 4, 0, steel}, {'b', 17, 7, 9, 4, 0, steel}}},
        {"#ombreira", {{'d', 16, 20, 12, 0, 0, white}, {'d', 16, 20, 7, 0, 0, dark}, {'d', 16, 20, 5.5f, 0, 0, white}}},
        {"#bracal", {{'b', 10, 4, 12, 24, 0, white}, {'l', 10, 12, 22, 12, 1.5f, dark}, {'l', 10, 20, 22, 20, 1.5f, dark}}},
        {"#cotoveleira", {{'l', 6, 8, 16, 18, 7, white}, {'l', 16, 18, 26, 10, 7, white}, {'c', 16, 18, 6, 0, 0, white}, {'c', 16, 18, 3, 0, 0, dark}}},
        {"#antebraco", {{'b', 6, 9, 20, 14, 0, white}, {'l', 12, 9, 12, 23, 1.5f, dark}, {'l', 19, 9, 19, 23, 1.5f, dark}, {'b', 4, 13, 2, 6, 0, steel}, {'b', 26, 13, 2, 6, 0, steel}}},
        {"#relogio", {{'b', 12, 3, 8, 26, 0, steel}, {'c', 16, 16, 7, 0, 0, white}, {'c', 16, 16, 5, 0, 0, dark}, {'l', 16, 16, 16, 13, 1.5f, white}}},
        {"#virilha", {{'b', 6, 6, 20, 6, 0, steel}, {'l', 10, 12, 16, 26, 6, white}, {'l', 22, 12, 16, 26, 6, white}, {'b', 10, 10, 12, 8, 0, white}}},
        {"#coxal", {{'b', 9, 4, 14, 22, 0, white}, {'l', 9, 11, 23, 11, 1.5f, dark}, {'l', 9, 18, 23, 18, 1.5f, dark}, {'b', 11, 26, 10, 3, 0, steel}}},
        {"#joelheira", {{'c', 16, 16, 9, 0, 0, white}, {'c', 16, 16, 5, 0, 0, dark}, {'b', 5, 9, 4, 14, 0, steel}, {'b', 23, 9, 4, 14, 0, steel}}},
        {"#caneleira", {{'b', 10, 3, 12, 26, 0, white}, {'c', 16, 7, 5, 0, 0, white}, {'l', 10, 15, 22, 15, 1.5f, dark}, {'l', 10, 22, 22, 22, 1.5f, dark}}},
        {"#bolsa_peito", {{'l', 5, 3, 13, 13, 2, steel}, {'l', 27, 3, 19, 13, 2, steel}, {'b', 7, 12, 18, 14, 0, white}, {'b', 7, 12, 18, 4, 0, steel}}},
        {"#coldre", {{'b', 5, 6, 22, 5, 0, steel}, {'b', 10, 9, 10, 19, 0, white}, {'b', 13, 9, 4, 6, 0, dark}}},
        {"#bornal", {{'b', 5, 6, 22, 3, 0, steel}, {'b', 5, 22, 22, 3, 0, steel}, {'b', 9, 4, 14, 24, 0, white}, {'b', 9, 4, 14, 6, 0, steel}}},
        {"#fome", {{'c', 20, 11, 8, 0, 0, black}, {'l', 15, 16, 7, 24, 4, black}, {'c', 5.5f, 23, 2.8f, 0, 0, black}, {'c', 8.5f, 26, 2.8f, 0, 0, black}, {'l', 21, 7, 24, 10, 2, white}}},
        {"#sede", {{'c', 16, 20, 8.5f, 0, 0, black}, {'l', 16, 4, 11, 16, 5, black}, {'l', 16, 4, 21, 16, 5, black}, {'l', 16, 7, 16, 16, 6, black}, {'c', 13, 21, 2.4f, 0, 0, white}}},
        {"#sono", {{'l', 4, 8, 17, 8, 3.5f, black}, {'l', 16, 8, 5, 22, 3.5f, black}, {'l', 4, 23, 18, 23, 3.5f, black}, {'l', 20, 15, 28, 15, 2.5f, black}, {'l', 27, 15, 21, 24, 2.5f, black}, {'l', 20, 25, 29, 25, 2.5f, black}}},
        {"#cansaco", {{'b', 14.5f, 4, 3, 12, 0, black}, {'l', 16, 14, 10, 17, 3, black}, {'l', 16, 14, 22, 17, 3, black}, {'c', 9, 17, 5, 0, 0, black}, {'b', 4, 17, 9, 10, 0, black}, {'c', 23, 17, 5, 0, 0, black}, {'b', 19, 17, 9, 10, 0, black}}},
        {"#estresse", {{'l', 20, 3, 10, 18, 5, black}, {'l', 9, 17, 23, 15, 4, black}, {'l', 22, 14, 12, 29, 5, black}}},
        {"#panico", {{'l', 16, 4, 16, 20, 6, black}, {'c', 16, 26, 3.4f, 0, 0, black}}},
        {"#dor", {{'l', 16, 3, 16, 29, 3.5f, black}, {'l', 3, 16, 29, 16, 3.5f, black}, {'l', 7, 7, 25, 25, 3.5f, black}, {'l', 25, 7, 7, 25, 3.5f, black}, {'c', 16, 16, 7, 0, 0, black}, {'c', 16, 16, 3, 0, 0, white}}},
        {"#tristeza", {{'c', 16, 16, 12.5f, 0, 0, black}, {'c', 11.5f, 13, 2, 0, 0, white}, {'c', 20.5f, 13, 2, 0, 0, white}, {'d', 16, 24, 6, 0, 0, white}, {'d', 16, 25, 4.6f, 0, 0, black}}},
        {"#temperatura", {{'l', 14, 4, 14, 22, 7, black}, {'c', 14, 24, 6, 0, 0, black}, {'l', 14, 10, 14, 24, 2, white}, {'c', 14, 24, 3, 0, 0, white}, {'l', 21, 7, 26, 7, 2, black}, {'l', 21, 12, 26, 12, 2, black}, {'l', 21, 17, 26, 17, 2, black}}},
        {"#molhado", {{'d', 16, 16, 12.5f, 0, 0, black}, {'l', 16, 14, 16, 27, 2.5f, black}, {'l', 16, 27, 21, 27, 2.5f, black}, {'l', 21, 27, 21, 24, 2.5f, black}, {'l', 7, 20, 6, 24, 2, black}, {'l', 27, 20, 26, 24, 2, black}}},
        {"#enjoo", {{'c', 16, 16, 12.5f, 0, 0, black}, {'l', 9, 10, 14, 15, 2, white}, {'l', 14, 10, 9, 15, 2, white}, {'l', 18, 10, 23, 15, 2, white}, {'l', 23, 10, 18, 15, 2, white}, {'l', 10, 21, 13, 19.5f, 2, white}, {'l', 13, 19.5f, 19, 22.5f, 2, white}, {'l', 19, 22.5f, 22, 21, 2, white}}},
        {"#infeccao", {{'c', 16, 10, 7, 0, 0, black}, {'c', 9.5f, 21, 7, 0, 0, black}, {'c', 22.5f, 21, 7, 0, 0, black}, {'c', 16, 9, 3.4f, 0, 0, white}, {'c', 8.5f, 22, 3.4f, 0, 0, white}, {'c', 23.5f, 22, 3.4f, 0, 0, white}, {'c', 16, 17.5f, 2, 0, 0, white}}},
        {"#febre", {{'c', 16, 21, 8.5f, 0, 0, black}, {'l', 18, 3, 12, 18, 6, black}, {'l', 24, 10, 20, 20, 6, black}, {'l', 9, 12, 10, 20, 4, black}, {'c', 16, 23, 4, 0, 0, white}, {'l', 17, 15, 16, 22, 3, white}}},
        {"#sobrecarga", {{'c', 16, 8, 5.5f, 0, 0, black}, {'c', 16, 8, 2.6f, 0, 0, white}, {'b', 9, 12, 14, 8, 0, black}, {'b', 5, 18, 22, 10, 0, black}}},
        {"#ossos", {{'l', 9, 23, 23, 9, 5, white}, {'c', 7, 22, 3.8f, 0, 0, white}, {'c', 10, 25.5f, 3.8f, 0, 0, white}, {'c', 22, 6.5f, 3.8f, 0, 0, white}, {'c', 25, 10, 3.8f, 0, 0, white}}},
        {"#termometro", {{'l', 14, 4, 14, 22, 7, white}, {'c', 14, 24, 6, 0, 0, white}, {'l', 14, 11, 14, 24, 2.4f, red}, {'c', 14, 24, 3.6f, 0, 0, red}, {'l', 21, 7, 26, 7, 2, steel}, {'l', 21, 12, 26, 12, 2, steel}, {'l', 21, 17, 26, 17, 2, steel}}},
        {"#vento", {{'l', 3, 11, 21, 11, 2.6f, white}, {'l', 21, 11, 24, 8, 2.6f, white}, {'l', 24, 8, 21, 4.5f, 2.6f, white}, {'l', 21, 4.5f, 18, 6, 2.6f, white}, {'l', 3, 17, 28, 17, 2.6f, water}, {'l', 3, 23, 19, 23, 2.6f, white}, {'l', 19, 23, 22, 26, 2.6f, white}, {'l', 22, 26, 18, 28.5f, 2.6f, white}}},
        {"#permeavel", {{'l', 16, 2, 16, 8, 3, water}, {'c', 16, 9, 4.5f, 0, 0, water}, {'b', 3, 16, 9, 3.5f, 0, white}, {'b', 20, 16, 9, 3.5f, 0, white}, {'l', 16, 19, 16, 25, 2.5f, water}, {'c', 16, 26, 3.5f, 0, 0, water}}},
        {"#balistica", {{'b', 6, 5, 20, 12, 0, steel}, {'l', 9, 16, 16, 26, 6, steel}, {'l', 23, 16, 16, 26, 6, steel}, {'b', 9, 15, 14, 6, 0, steel}, {'c', 16, 12, 3, 0, 0, dark}, {'b', 13, 12, 6, 6, 0, dark}, {'b', 13, 19, 6, 2, 0, dark}}},
        {"#corte", {{'l', 14, 18, 27, 4, 6, white}, {'l', 16, 19.5f, 28, 5, 2, steel}, {'l', 10, 14, 18, 21, 2.5f, steel}, {'l', 5, 27, 13, 18, 5, leather}}},
        {"camiseta", {{'b', 9, 7, 14, 20, 0, white}, {'l', 10, 9, 4, 15, 5, white}, {'l', 22, 9, 28, 15, 5, white}, {'c', 16, 7, 3, 0, 0, dark}}},
        {"jaqueta", {{'b', 8, 6, 16, 21, 0, leather}, {'l', 9, 8, 4, 23, 5, leather}, {'l', 23, 8, 28, 23, 5, leather}, {'l', 16, 7, 16, 27, 1.5f, yellow}, {'b', 10, 18, 4, 1.5f, 0, dark}, {'b', 18, 18, 4, 1.5f, 0, dark}}},
        {"calca", {{'b', 9, 4, 14, 8, 0, denim}, {'l', 12, 10, 11, 29, 6, denim}, {'l', 20, 10, 21, 29, 6, denim}, {'b', 9, 4, 14, 2, 0, {46, 66, 106, 255}}}},
        {"botas", {{'b', 5, 6, 7, 16, 0, leather}, {'b', 5, 19, 11, 6, 0, leather}, {'b', 5, 25, 11, 2, 0, black}, {'b', 18, 6, 7, 16, 0, leather}, {'b', 18, 19, 11, 6, 0, leather}, {'b', 18, 25, 11, 2, 0, black}}},
        {"bone", {{'d', 14, 21, 10, 0, 0, red}, {'b', 14, 20, 16, 3, 0, {140, 40, 34, 255}}}},
        {"capacete", {{'d', 16, 19, 11.5f, 0, 0, olive}, {'b', 3, 18, 26, 4, 0, moss}, {'l', 8, 22, 12, 28, 1.5f, dark}, {'l', 24, 22, 20, 28, 1.5f, dark}}},
        {"balaclava", {{'d', 16, 15, 10, 0, 0, dark}, {'b', 6, 15, 20, 13, 0, dark}, {'b', 9, 13, 14, 5, 0, wood}, {'c', 12.5f, 15.5f, 1.3f, 0, 0, black}, {'c', 19.5f, 15.5f, 1.3f, 0, 0, black}}},
        {"cachecol", {{'b', 6, 7, 20, 8, 0, red}, {'b', 17, 12, 7, 16, 0, red}, {'b', 17, 21, 7, 2, 0, white}, {'b', 17, 25, 7, 2, 0, white}}},
        {"colete", {{'b', 8, 10, 16, 17, 0, moss}, {'l', 10.5f, 11, 10.5f, 4, 4, moss}, {'l', 21.5f, 11, 21.5f, 4, 4, moss}, {'b', 10, 11, 12, 6, 0, olive}, {'b', 9.5f, 19, 5, 6, 0, olive}, {'b', 17.5f, 19, 5, 6, 0, olive}}},
        {"luvas", {{'b', 9, 12, 12, 11, 0, leather}, {'l', 10.5f, 13, 10.5f, 6, 3, leather}, {'l', 15, 13, 15, 4, 3.4f, leather}, {'l', 19.5f, 13, 19.5f, 6, 3, leather}, {'l', 20, 20, 26, 13, 4, leather}, {'b', 8, 24, 14, 5, 0, wood}}},
        {"cinto", {{'b', 2, 10, 28, 5, 0, leather}, {'b', 13, 8, 6, 9, 0, yellow}, {'b', 4, 14, 7, 11, 0, wood}, {'b', 21, 14, 7, 11, 0, wood}}},
        {"pochete", {{'l', 2, 11, 30, 11, 2, dark}, {'b', 6, 10, 20, 14, 0, denim}, {'l', 8, 14, 24, 14, 1.5f, steel}, {'b', 10, 17, 12, 5, 0, {52, 74, 114, 255}}}},
        {"mochila", {{'b', 12, 2, 8, 4, 0, dark}, {'b', 7, 5, 18, 24, 0, olive}, {'b', 3, 15, 5, 11, 0, moss}, {'b', 24, 15, 5, 11, 0, moss}, {'b', 10, 16, 12, 10, 0, moss}, {'l', 7, 12, 25, 12, 1.5f, black}}},
        {"mochila_escolar", {{'b', 12, 3, 8, 4, 0, dark}, {'b', 7, 6, 18, 22, 0, red}, {'b', 10, 17, 12, 9, 0, {140, 40, 34, 255}}, {'l', 10, 12, 22, 12, 1.5f, white}}},
        {"agua", {{'b', 13, 2, 6, 4, 0, denim}, {'b', 11, 7, 10, 23, 0, water}, {'b', 11, 14, 10, 8, 0, white}}},
        {"feijao", {{'b', 8, 5, 16, 23, 0, steel}, {'b', 8, 9, 16, 15, 0, red}, {'c', 16, 16, 3.5f, 0, 0, leather}}},
        {"barra", {{'l', 5, 24, 27, 8, 9, yellow}, {'l', 9, 21, 23, 11, 5, leather}}},
        {"arroz", {{'b', 6, 5, 20, 24, 0, white}, {'b', 6, 3, 20, 3, 0, steel}, {'b', 9, 12, 14, 9, 0, denim}}},
        {"bandagem", {{'c', 13, 16, 10, 0, 0, white}, {'c', 13, 16, 4, 0, 0, steel}, {'b', 13, 22, 16, 4, 0, white}}},
        {"gaze", {{'b', 5, 7, 22, 19, 0, white}, {'b', 7, 9, 18, 15, 0, {206, 210, 206, 255}}, {'l', 7, 13, 25, 13, 1, white}, {'l', 7, 17, 25, 17, 1, white}, {'l', 7, 21, 25, 21, 1, white}, {'l', 12, 9, 12, 24, 1, white}, {'l', 16, 9, 16, 24, 1, white}, {'l', 20, 9, 20, 24, 1, white}}},
        {"atadura", {{'b', 6, 9, 14, 15, 0, {214, 190, 150, 255}}, {'c', 20, 16.5f, 7.5f, 0, 0, {232, 212, 176, 255}}, {'c', 20, 16.5f, 4.5f, 0, 0, {190, 162, 122, 255}}, {'c', 20, 16.5f, 2, 0, 0, {232, 212, 176, 255}}, {'b', 4, 22, 16, 3, 0, {232, 212, 176, 255}}}},
        {"torniquete", {{'l', 3, 21, 29, 21, 5, black}, {'l', 3, 21, 8, 21, 5, orange}, {'b', 12, 17, 9, 8, 0, dark}, {'l', 9, 14, 25, 9, 3, steel}, {'l', 17, 12, 17, 18, 2, steel}}},
        {"tala", {{'l', 9, 4, 9, 28, 5, orange}, {'l', 23, 4, 23, 28, 5, orange}, {'l', 5, 10, 27, 10, 3, white}, {'l', 5, 22, 27, 22, 3, white}}},
        {"antisseptico", {{'b', 12, 3, 8, 5, 0, white}, {'b', 8, 9, 16, 20, 0, leather}, {'b', 8, 14, 16, 10, 0, white}, {'b', 14.5f, 15, 3, 8, 0, red}, {'b', 12, 17.5f, 8, 3, 0, red}}},
        {"analgesico", {{'b', 3, 8, 26, 17, 0, white}, {'b', 3, 8, 26, 5, 0, red}, {'c', 11, 19, 3, 0, 0, red}, {'c', 21, 19, 3, 0, 0, red}}},
        {"betabloqueador", {{'b', 10, 3, 12, 5, 0, white}, {'b', 8, 9, 16, 20, 0, orange}, {'b', 8, 14, 16, 9, 0, white}, {'l', 11, 19, 14, 19, 1.5f, red}, {'l', 14, 19, 16, 16, 1.5f, red}, {'l', 16, 16, 18, 21, 1.5f, red}, {'l', 18, 21, 21, 19, 1.5f, red}}},
        {"sonifero", {{'b', 10, 3, 12, 5, 0, white}, {'b', 8, 9, 16, 20, 0, denim}, {'b', 8, 14, 16, 9, 0, white}, {'c', 16, 18.5f, 3.6f, 0, 0, denim}, {'c', 17.8f, 17.4f, 3, 0, 0, white}}},
        {"calmante", {{'b', 10, 3, 12, 5, 0, white}, {'b', 8, 9, 16, 20, 0, olive}, {'b', 8, 14, 16, 9, 0, white}, {'l', 12, 21, 19, 16, 3, olive}}},
        {"antidepressivo", {{'b', 10, 3, 12, 5, 0, white}, {'b', 8, 9, 16, 20, 0, yellow}, {'b', 8, 14, 16, 9, 0, white}, {'c', 16, 18.5f, 3.4f, 0, 0, yellow}}},
        {"antibiotico", {{'l', 8, 22, 15, 15, 9, red}, {'l', 15, 15, 23, 7, 9, white}, {'c', 8, 22, 4.5f, 0, 0, red}, {'c', 23, 7.5f, 4.5f, 0, 0, white}}},
        {"antiemetico", {{'b', 3, 8, 26, 17, 0, white}, {'b', 3, 8, 26, 5, 0, moss}, {'b', 8, 17, 6, 4, 0, moss}, {'b', 18, 17, 6, 4, 0, moss}}},
        {"manta", {{'b', 4, 7, 24, 19, 0, steel}, {'b', 4, 7, 24, 4, 0, yellow}, {'l', 7, 14, 25, 14, 1, white}, {'l', 7, 18, 25, 18, 1, white}, {'l', 7, 22, 25, 22, 1, white}}},
        {"toalha", {{'b', 5, 6, 22, 21, 0, water}, {'b', 5, 20, 22, 3, 0, white}, {'b', 15.5f, 6, 1, 21, 0, denim}}},
        {"martelo", {{'l', 8, 28, 20, 10, 3.5f, wood}, {'l', 13, 5, 26, 13, 6, steel}}},
        {"serrote", {{'l', 12, 18, 29, 5, 6, steel}, {'l', 4, 25, 12, 18, 8, wood}}},
        {"chave_fenda", {{'l', 14, 18, 27, 5, 2.5f, steel}, {'l', 4, 28, 14, 18, 6, red}}},
        {"lanterna", {{'l', 5, 27, 18, 14, 6, dark}, {'l', 18, 14, 23, 9, 10, dark}, {'l', 23, 9, 25, 7, 10, yellow}}},
        {"pe_de_cabra", {{'l', 6, 27, 24, 7, 3, red}, {'l', 24, 7, 28, 10, 3, red}, {'l', 6, 27, 3, 25, 3, red}}},
        {"machado", {{'l', 6, 29, 22, 6, 3, wood}, {'l', 18, 4, 27, 12, 9, red}, {'l', 23, 4, 30, 10, 3, steel}}},
        {"faca", {{'l', 13, 18, 28, 4, 4, steel}, {'l', 5, 27, 13, 18, 4.5f, black}}},
        {"taco", {{'l', 5, 28, 14, 18, 3, wood}, {'l', 14, 18, 27, 5, 6, wood}, {'c', 5, 28, 2.5f, 0, 0, leather}}},
        {"espingarda", {{'l', 9, 22, 30, 5, 2.5f, dark}, {'l', 12, 21, 24, 11, 3, steel}, {'l', 2, 28, 11, 20, 5, wood}}},
        {"cartucho", {{'b', 7, 6, 7, 14, 0, red}, {'b', 7, 20, 7, 6, 0, yellow}, {'b', 18, 6, 7, 14, 0, red}, {'b', 18, 20, 7, 6, 0, yellow}}},
        {"prego", {{'l', 8, 8, 24, 26, 2, steel}, {'l', 5, 11, 11, 5, 2.5f, steel}, {'l', 18, 5, 14, 27, 2, steel}, {'l', 15, 4, 21, 5, 2.5f, steel}}},
        {"tabua", {{'l', 4, 26, 28, 6, 8, wood}, {'l', 7, 24, 25, 9, 1, leather}}},
        {"fita", {{'c', 16, 16, 12, 0, 0, steel}, {'c', 16, 16, 6, 0, 0, leather}, {'c', 16, 16, 4.5f, 0, 0, black}}},
        {"pilha", {{'b', 13.5f, 4, 5, 3, 0, steel}, {'b', 10, 7, 12, 22, 0, black}, {'b', 10, 7, 12, 8, 0, yellow}}},
        {"corda", {{'c', 16, 16, 12, 0, 0, wood}, {'c', 16, 16, 9, 0, 0, leather}, {'c', 16, 16, 7, 0, 0, wood}, {'c', 16, 16, 4, 0, 0, black}, {'l', 24, 24, 29, 29, 3, wood}}},
        {"galao", {{'b', 6, 9, 20, 20, 0, red}, {'l', 9, 6, 19, 6, 3, red}, {'b', 22, 4, 5, 6, 0, yellow}, {'l', 10, 13, 22, 25, 2, {140, 40, 34, 255}}, {'l', 22, 13, 10, 25, 2, {140, 40, 34, 255}}}},
    };
    return all;
}
// In the order of Slot. Empty places borrow the drawing of an item when there is one.
constexpr const char *slotDrawings[] = {
    "#mao", "#capacete", "camiseta", "jaqueta", "calca", "botas", "mochila", "espingarda", "cinto", "pochete", "#touca", "#visao",
    "#oculos", "#mascara", "#colar", "#regata", "#colete", "#bolso", "#luva", "#luva", "#calca_baixo", "calca", "#meia", "cinto",
    "#mao", "#fone", "#goggles", "#rosto", "#gorjal", "#carregador", "#ombreira", "#bracal", "#cotoveleira", "#antebraco",
    "#relogio", "#virilha", "#coxal", "#joelheira", "#caneleira", "#bolsa_peito", "lanterna", "#coldre", "#bornal", "#bornal", "espingarda",
    "pochete", "espingarda", "faca", "faca", "#coldre"};
static_assert(sizeof slotDrawings / sizeof *slotDrawings == Slots, "one drawing for each place of the body");
// In the order of need. Made for a square of its colour.
constexpr const char *needDrawings[need::Count] = {
    "#fome", "#sede", "#sono", "#cansaco", "#estresse", "#panico", "#dor", "#tristeza", "#temperatura", "#molhado", "#enjoo",
    "#infeccao", "#febre", "#sobrecarga"};
// In the order of HealthPage::View.
constexpr const char *viewDrawings[] = {"#ossos", "#termometro", "jaqueta", "#vento", "#permeavel", "#balistica", "#corte"};
constexpr int viewCount = sizeof viewDrawings / sizeof *viewDrawings;
// Place of each drawing, from the lowest kind: tabs of the body, needs, places of the body, the three containers and the item types.
const std::vector<int> &places() {
    static const std::vector<int> found = [] {
        std::vector<int> list;
        auto add = [&](const char *id) {
            const auto &all = drawings();
            int at = -1;
            for (size_t i = 0; i < all.size(); i++)
                if (!strcmp(all[i].id, id))
                    at = int(i);
            list.push_back(at);
        };
        for (int i = viewCount - 1; i >= 0; i--)
            add(viewDrawings[i]);
        for (int i = need::Count - 1; i >= 0; i--)
            add(needDrawings[i]);
        for (int slot = Slots - 1; slot >= 0; slot--)
            add(slotDrawings[slot]);
        for (auto id : {"#movel", "#chao", "#corpo"})
            add(id);
        for (int i = 0; i < itemTypeCount; i++) { // Without its own drawing, the grey one of where it is worn.
            add(itemTypes[i].id);
            if (list.back() < 0 && itemTypes[i].wear != NoSlot && slotDrawings[itemTypes[i].wear][0] == '#') {
                list.pop_back();
                add(slotDrawings[itemTypes[i].wear]);
            }
        }
        return list;
    }();
    return found;
}
} // namespace

void drawListIcon(float x, float y, Color accent, float alpha) {
    for (int k = 0; k < 3; k++) {
        DrawRectangleRec({x - 10, y + 5 + k * 6.f, 3, 3}, Fade(accent, alpha));
        DrawRectangleRec({x - 4, y + 5 + k * 6.f, 14, 3}, Fade(paper, alpha));
    }
}
void drawIcon(int kind, float x, float y, float size, float alpha) {
    const float u = size / 32;
    const int at = places()[kind + 3 + Slots + need::Count + viewCount];
    if (at < 0) {
        DrawRectangleRec({x + 6 * u, y + 6 * u, 20 * u, 20 * u}, Fade(tones[itemTypes[kind].category], alpha));
        return;
    }
    for (const Stroke &s : drawings()[at].strokes) {
        Color color = s.color;
        if (kind <= slotIcon(0) && kind > needIcon(0)) // Darker steps of grey keep the shape readable.
            color.r = color.g = color.b = (unsigned char)(34 + (color.r + color.g + color.b) / 18);
        color = Fade(color, alpha);
        if (s.shape == 'b')
            DrawRectangleRec({x + s.a * u, y + s.b * u, s.c * u, s.d * u}, color);
        else if (s.shape == 'l')
            DrawLineEx({x + s.a * u, y + s.b * u}, {x + s.c * u, y + s.d * u}, s.e * u, color);
        else if (s.shape == 'd')
            DrawCircleSector({x + s.a * u, y + s.b * u}, s.c * u, 180, 360, 12, color);
        else
            DrawCircleSector({x + s.a * u, y + s.b * u}, s.c * u, 0, 360, 16, color);
    }
}
