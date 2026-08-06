![C](https://img.shields.io/badge/C-00599C?style=flat&logo=c&logoColor=white)

# TP3 — Diccionario con Tabla de Hash (Open Addressing) en C

Implementación de un diccionario clave-valor desde cero usando una tabla de
hash con direccionamiento abierto, con `put`/`get`/`delete` en O(1)
amortizado — la misma idea de estructura que resuelve cachés y tablas de
símbolos en la vida real.

## Conceptos aplicados

- **Hashing**: función FNV-1a sobre las claves (strings).
- **Open addressing con probing lineal** para resolver colisiones, en lugar
  de listas encadenadas por bucket.
- **Borrado perezoso (tombstones)**: al borrar una clave no se libera el
  slot, se marca como "borrado" para no romper las cadenas de probing de
  otras claves que colisionaron antes.
- **Rehashing dinámico**: la tabla duplica su capacidad cuando la ocupación
  (elementos + tombstones) supera el 70%, evitando que el borrado repetido
  degrade el rendimiento a O(n).

## Cómo correrlo

```bash
make compile && make tests   # compila y corre los tests bajo Valgrind
# o
make docker
```

## Detalles técnicos

El tamaño de la tabla siempre es potencia de 2, lo que permite calcular la
posición con una máscara de bits (`hash & (capacidad - 1)`) en vez de un
módulo (`%`), más rápido a nivel de CPU. Además, cada slot guarda el hash ya
calculado (`hash_guardado`), así que al hacer rehash se reubican las claves
sin tener que recalcular el hash de cada string.
