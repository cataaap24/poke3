// Tipos, colores y tabla de efectividad.
import { icono } from './iconos.js';
// La tabla es la misma que usa el motor en C++ (src/motor/Tipos.cpp). Aqui
// solo se usa para mostrar pistas ("súper eficaz") antes de atacar; quien
// decide el daño de verdad es el servidor.

export const TIPOS = {
  normal:   { nombre: 'Normal',    color: '#A8A77A', texto: '#1f2433' },
  fire:     { nombre: 'Fuego',     color: '#EE8130', texto: '#1f2433' },
  water:    { nombre: 'Agua',      color: '#6390F0', texto: '#ffffff' },
  grass:    { nombre: 'Planta',    color: '#7AC74C', texto: '#1f2433' },
  electric: { nombre: 'Eléctrico', color: '#F7D02C', texto: '#1f2433' },
  ice:      { nombre: 'Hielo',     color: '#96D9D6', texto: '#1f2433' },
  fighting: { nombre: 'Lucha',     color: '#C22E28', texto: '#ffffff' },
  poison:   { nombre: 'Veneno',    color: '#A33EA1', texto: '#ffffff' },
  ground:   { nombre: 'Tierra',    color: '#E2BF65', texto: '#1f2433' },
  flying:   { nombre: 'Volador',   color: '#A98FF3', texto: '#1f2433' },
  psychic:  { nombre: 'Psíquico',  color: '#F95587', texto: '#ffffff' },
  bug:      { nombre: 'Bicho',     color: '#A6B91A', texto: '#1f2433' },
  rock:     { nombre: 'Roca',      color: '#B6A136', texto: '#1f2433' },
  ghost:    { nombre: 'Fantasma',  color: '#735797', texto: '#ffffff' },
  dragon:   { nombre: 'Dragón',    color: '#6F35FC', texto: '#ffffff' },
  dark:     { nombre: 'Siniestro', color: '#705746', texto: '#ffffff' },
  steel:    { nombre: 'Acero',     color: '#B7B7CE', texto: '#1f2433' },
  fairy:    { nombre: 'Hada',      color: '#D685AD', texto: '#1f2433' },
  none:     { nombre: '???',       color: '#8a90a0', texto: '#ffffff' },
};

const ORDEN = ['normal', 'fire', 'water', 'grass', 'electric', 'ice', 'fighting', 'poison', 'ground',
  'flying', 'psychic', 'bug', 'rock', 'ghost', 'dragon', 'dark', 'steel', 'fairy'];

// Multiplicado por 2: 0 inmune, 1 poco eficaz, 2 normal, 4 súper eficaz.
const TABLA = [
  [2,2,2,2,2,2,2,2,2,2,2,2,1,0,2,2,1,2],
  [2,1,1,4,2,4,2,2,2,2,2,4,1,2,1,2,4,2],
  [2,4,1,1,2,2,2,2,4,2,2,2,4,2,1,2,2,2],
  [2,1,4,1,2,2,2,1,4,1,2,1,4,2,1,2,1,2],
  [2,2,4,1,1,2,2,2,0,4,2,2,2,2,1,2,2,2],
  [2,1,1,4,2,1,2,2,4,4,2,2,2,2,4,2,1,2],
  [4,2,2,2,2,4,2,1,2,1,1,1,4,0,2,4,4,1],
  [2,2,2,4,2,2,2,1,1,2,2,2,1,1,2,2,0,4],
  [2,4,2,1,4,2,2,4,2,0,2,1,4,2,2,2,4,2],
  [2,2,2,4,1,2,4,2,2,2,2,4,1,2,2,2,1,2],
  [2,2,2,2,2,2,4,4,2,2,1,2,2,2,2,0,1,2],
  [2,1,2,4,2,2,1,1,2,1,4,2,2,1,2,4,1,1],
  [2,4,2,2,2,4,1,2,1,4,2,4,2,2,2,2,1,2],
  [0,2,2,2,2,2,2,2,2,2,4,2,2,4,2,1,2,2],
  [2,2,2,2,2,2,2,2,2,2,2,2,2,2,4,2,1,0],
  [2,2,2,2,2,2,1,2,2,2,4,2,2,4,2,1,2,1],
  [2,1,1,2,1,4,2,2,2,2,2,2,4,2,2,2,1,4],
  [2,1,2,2,2,2,4,1,2,2,2,2,2,2,4,4,1,2],
];

export function efectividad(tipoAtaque, tiposDefensa) {
  const a = ORDEN.indexOf(tipoAtaque);
  if (a < 0) return 1;
  return tiposDefensa.reduce((total, t) => {
    const d = ORDEN.indexOf(t);
    return d < 0 ? total : total * (TABLA[a][d] / 2);
  }, 1);
}

export function textoEfectividad(mult) {
  if (mult === 0) return 'No le afecta';
  if (mult >= 4) return 'Muy eficaz';
  if (mult > 1) return 'Súper eficaz';
  if (mult < 1) return 'Poco eficaz';
  return '';
}

export const ESTADOS = {
  burn:      { nombre: 'Quemado',    color: '#EE8130' },
  paralysis: { nombre: 'Paralizado', color: '#d9b51e' },
  poison:    { nombre: 'Envenenado', color: '#A33EA1' },
  sleep:     { nombre: 'Dormido',    color: '#8a90a0' },
  freeze:    { nombre: 'Congelado',  color: '#5fb3ae' },
};

export function chipTipo(tipo) {
  const t = TIPOS[tipo] ?? TIPOS.none;
  const span = document.createElement('span');
  span.className = 'chip-tipo';
  span.append(icono(tipo in TIPOS ? tipo : 'none', 'icono-chip'), document.createTextNode(t.nombre));
  span.style.setProperty('--tipo', t.color);
  span.style.setProperty('--tipo-texto', t.texto);
  return span;
}
