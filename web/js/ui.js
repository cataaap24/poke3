// Utilidades de interfaz compartidas por app.js y batalla.js.

export const $ = (sel) => document.querySelector(sel);

export function crear(tag, clase, texto) {
  const el = document.createElement(tag);
  if (clase) el.className = clase;
  if (texto !== undefined) el.textContent = texto;
  return el;
}

export function irA(nombre) {
  document.querySelectorAll('.pantalla').forEach((p) => p.classList.toggle('activa', p.id === `pantalla-${nombre}`));
  window.scrollTo({ top: 0 });
  const titulo = document.querySelector(`#pantalla-${nombre} h1, #pantalla-${nombre} h2`);
  if (titulo) { titulo.setAttribute('tabindex', '-1'); titulo.focus({ preventScroll: true }); }
}

export async function conCarga(texto, tarea) {
  $('#cargando-texto').textContent = texto;
  $('#cargando').hidden = false;
  try { return await tarea(); } finally { $('#cargando').hidden = true; }
}

export const SPRITE = (id) => `https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/${id}.png`;
export const ARTE = (id) => `https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/other/official-artwork/${id}.png`;

export const movimientoReducido = () => window.matchMedia('(prefers-reduced-motion: reduce)').matches;
