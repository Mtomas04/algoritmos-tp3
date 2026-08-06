#include <string.h>
#include "tp3.h"
#include <stdlib.h>
#include <stdio.h>

#define SIZE_INICIAL  4096
#define LIBRE   0
#define OCUPADO 1
#define BORRADO  -1

typedef struct slot {
    const char* clave;
    void* valor;
    int   estado; //uso int -1(borrado) , 0(libre) y 1(ocupado) 
    size_t hash_guardado;
} slot_t;

typedef struct dictionary {
    slot_t* tabla; 
    size_t capacidad; 
    size_t size;
    size_t borrados;
    destroy_f destroy;
} dictionary_t;
bool rehash(dictionary_t *dict);

size_t hash(const char *key) {
    size_t h = 14695981039346656037ULL;
    while (*key)
        h = (h ^ (unsigned char)*key++) * 1099511628211ULL;
    return h;
}


char *duplicar(const char *clave) {
    char *copia = malloc(strlen(clave) + 1);
    if (!copia) return NULL;
    strcpy(copia, clave);
    return copia;
} //funcion auxiliar para duplicar

bool buscar(dictionary_t *dict, const char *key, size_t *pos){
  size_t h = hash(key); 
  size_t H = h & (dict->capacidad - 1);
  while (dict->tabla[H].estado != LIBRE){
    if (dict->tabla[H].estado == OCUPADO && dict->tabla[H].hash_guardado == h && strcmp(dict->tabla[H].clave, key) == 0){
      *pos = H;
      return true;
    }
    H = (H+1) & (dict->capacidad - 1);
  }
  return false;
}

dictionary_t *dictionary_create(destroy_f destroy){
  dictionary_t *nuevo_dic = malloc(sizeof(dictionary_t));
  if (!nuevo_dic) return NULL;
  nuevo_dic->capacidad = SIZE_INICIAL;
  nuevo_dic->size = 0;
  nuevo_dic->borrados = 0;
  nuevo_dic->destroy = destroy;
  nuevo_dic->tabla = calloc(nuevo_dic->capacidad, sizeof(slot_t)); //pone todos los slots en 0
  if (!nuevo_dic->tabla){
    free(nuevo_dic);
    return NULL;
  }
  return nuevo_dic;
}
void insertar_movido(dictionary_t *dict, const char *clave, void *valor , size_t h){
  size_t H = h & (dict->capacidad - 1);
  while (dict->tabla[H].estado == OCUPADO){
    H = (H+1) & (dict->capacidad - 1);
  }
  dict->tabla[H].clave  = clave;
  dict->tabla[H].valor  = valor;
  dict->tabla[H].estado = OCUPADO;
  dict->tabla[H].hash_guardado = h;
  dict->size++;
}

bool put_aux(dictionary_t *dict, const char *clave , void *valor){
  size_t pos;
  if (buscar(dict, clave, &pos)) {
    if (dict->destroy) {
      dict->destroy(dict->tabla[pos].valor);
    }
    dict->tabla[pos].valor = valor;
    return true;
  }
  size_t h = hash(clave);
  size_t H = h & (dict->capacidad - 1);
  while (dict->tabla[H].estado == OCUPADO) {
    H = (H+1) & (dict->capacidad - 1);
  }
  char *copia = duplicar(clave);
  if (!copia) return false;
  if (dict->tabla[H].estado == BORRADO) {
      dict->borrados--; 
  }
  dict->tabla[H].clave  = copia;
  dict->tabla[H].valor  = valor;
  dict->tabla[H].estado = OCUPADO;
  dict->tabla[H].hash_guardado = h;
  dict->size++;
  return true;
}

bool rehash(dictionary_t *dict){
  slot_t *aux = dict->tabla;
  size_t capacidad_vieja = dict->capacidad;
  dict->capacidad = dict->capacidad*2;
  dict->tabla = calloc(dict->capacidad , sizeof(slot_t));
  if(!dict->tabla){
    dict->tabla = aux;
    dict->capacidad = capacidad_vieja;
    return false;
  }
  dict->size = 0 ;
  dict->borrados = 0;
  for (int i=0 ; i< capacidad_vieja ; i++){
    if (aux[i].estado == OCUPADO){
      insertar_movido(dict, aux[i].clave, aux[i].valor , aux[i].hash_guardado);
    }
  }
  free(aux);
  return true;
}
bool dictionary_put(dictionary_t *dictionary, const char *key, void *value) {
  size_t ocupacion_total = dictionary->size + dictionary->borrados;
  if (ocupacion_total * 10 >= dictionary->capacidad * 7) {
        if (!rehash(dictionary)) {
            return false;
        }
  }
  return put_aux(dictionary, key, value);
}

void *dictionary_get(dictionary_t *dictionary, const char *key, bool *err) {
  size_t pos;
  if (buscar(dictionary, key, &pos)){
    *err = false;
    return dictionary->tabla[pos].valor;
  }
  *err = true;
  return NULL;
}
bool dictionary_delete(dictionary_t *dictionary, const char *key) {
  size_t pos;
  if (buscar(dictionary, key, &pos)){
    if(dictionary->destroy){
      dictionary->destroy(dictionary->tabla[pos].valor);
    }
    free((char*)dictionary->tabla[pos].clave);
    dictionary->tabla[pos].clave = NULL;
    dictionary->tabla[pos].estado = BORRADO;
    dictionary->size--;
    dictionary->borrados++;
    return true;
  }
  return false;
}

void *dictionary_pop(dictionary_t *dictionary, const char *key, bool *err) {
  size_t pos;
  if (buscar(dictionary, key, &pos)){
    void *valor = dictionary->tabla[pos].valor;
    free((char*)dictionary->tabla[pos].clave);
    dictionary->tabla[pos].clave = NULL;
    dictionary->tabla[pos].estado = BORRADO;
    dictionary->size--;
    dictionary->borrados++;
    *err = false;
    return valor;
  }
  *err = true;
  return NULL;
}

bool dictionary_contains(dictionary_t *dictionary, const char *key) {
  size_t pos;
  return buscar(dictionary, key, &pos);
}

size_t dictionary_size(dictionary_t *dictionary){
  return dictionary->size ;
}

void dictionary_destroy(dictionary_t *dictionary){
  for (int i=0 ; i< dictionary->capacidad ; i++){
    if(dictionary->tabla[i].estado == OCUPADO){
      if(dictionary->destroy){
        dictionary->destroy(dictionary->tabla[i].valor);
      }
      free((char*)dictionary->tabla[i].clave);
      dictionary->tabla[i].clave = NULL;
    }
  }
  free(dictionary->tabla);
  free(dictionary);
}

