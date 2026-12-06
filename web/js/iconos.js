// Íconos propios del juego (SVG de 24x24 dibujados para este proyecto).
// Uno por cada tipo y algunos de interfaz. Se pintan con currentColor, así
// que toman el color del texto donde se usen.

const ICONOS = {
  // ---- tipos ----
  normal: { d: 'M12 3a9 9 0 1 1 0 18 9 9 0 0 1 0-18zm0 4a5 5 0 1 0 0 10 5 5 0 0 0 0-10z', pares: true },
  fire: { d: 'M12 2c1 4 6 6 6 12a6 6 0 0 1-12 0c0-3 2-5 3-6 0 2 1 3 2 3 0-3-1-6 1-9z' },
  water: { d: 'M12 2C9 7 5 10.5 5 15a7 7 0 0 0 14 0c0-4.5-4-8-7-13z' },
  grass: { d: 'M20 4C10 4 4 9 4 16c0 1.5.3 2.8.8 4 1.5-5 5-9 10-11-4 3-7 7-8 11.5 1.2.6 3.1 1 5.2 1 6 0 9-6 8-17.5z' },
  electric: { d: 'M13.5 2 4 14h6.5l-1.5 8 9.5-12.5H12z' },
  ice: { d: 'M12 2v20M3.3 7l17.4 10M20.7 7 3.3 17M9 3.5l3 2.5 3-2.5M9 20.5l3-2.5 3 2.5', trazo: true },
  fighting: { d: 'M12 1l2.6 6.3L21 5l-2.7 6.2L23 15l-6.6.4L15 22l-3-5.8L9 22l-1.4-6.6L1 15l4.7-3.8L3 5l6.4 2.3z' },
  poison: { d: 'M12 2.5a5 5 0 1 1 0 10 5 5 0 0 1 0-10zM6 13.5a3.5 3.5 0 1 1 0 7 3.5 3.5 0 0 1 0-7zm11.5.5a3 3 0 1 1 0 6 3 3 0 0 1 0-6z' },
  ground: { d: 'M1.5 20 8 8.5l4 6.5 3-4.5 7.5 9.5z' },
  flying: { d: 'M2.5 19.5c2-9 8-14.5 19-15.5-2 3-4 4.3-6.2 5.2 2.2 0 3.4.5 4.5 1.2-2.2 2.2-4.4 3.2-7.6 3.4 1.2.5 2.2 1 3.3 1.2-3.3 3.1-7.7 4.1-13 4.5z' },
  psychic: { d: 'M12 12a1.5 1.5 0 1 1 1.5-1.5A3.6 3.6 0 1 1 8.6 14 5.8 5.8 0 1 1 18 7.8', trazo: true },
  bug: { d: 'M12 9a5 6 0 1 1 0 12 5 6 0 0 1 0-12zm0-6a3 3 0 1 1 0 6 3 3 0 0 1 0-6zM4.6 3.6l4 3.2-1 1.3-4-3.2zm14.8 0 1 1.3-4 3.2-1-1.3z' },
  rock: { d: 'M7 3.5h9.5l5.5 7.5-3.2 9.5H5.6L1.8 12z' },
  ghost: {
    d: 'M12 2a7 7 0 0 1 7 7v13l-2.5-2-2.3 2-2.2-2-2.2 2-2.3-2L5 22V9a7 7 0 0 1 7-7zM9.5 8a1.5 1.5 0 1 0 0 3 1.5 1.5 0 0 0 0-3zm5 0a1.5 1.5 0 1 0 0 3 1.5 1.5 0 0 0 0-3z',
    pares: true,
  },
  dragon: { d: 'M4.5 2.5c4.5 5 5.5 11.5 3.3 19.5 4.4-6.4 4.4-13.6-3.3-19.5zm6-.5c4.5 5.3 5.5 12.3 3.3 20 4.4-7 4.4-14.4-3.3-20zm6 1c4.3 5 5.2 11.3 3.2 18.5 3.6-6.3 3.6-12.7-3.2-18.5z' },
  dark: { d: 'M15 2.5a9.5 9.5 0 1 0 6.5 15.6A8.3 8.3 0 0 1 15 2.5z' },
  steel: { d: 'M12 1.5l9 5.2v10.6l-9 5.2-9-5.2V6.7zM12 8.4a3.6 3.6 0 1 0 0 7.2 3.6 3.6 0 0 0 0-7.2z', pares: true },
  fairy: { d: 'M11 2c1 5 3 7 8 8-5 1-7 3-8 8-1-5-3-7-8-8 5-1 7-3 8-8zm8.5 13c.4 2 1 2.6 3 3-2 .4-2.6 1-3 3-.4-2-1-2.6-3-3 2-.4 2.6-1 3-3z' },
  none: { d: 'M12 3a9 9 0 1 1 0 18 9 9 0 0 1 0-18z' },
  // ---- interfaz ----
  luchar: { d: 'M12 1l2.6 6.3L21 5l-2.7 6.2L23 15l-6.6.4L15 22l-3-5.8L9 22l-1.4-6.6L1 15l4.7-3.8L3 5l6.4 2.3z' },
  equipo: { d: 'M6 7.5a3.2 3.2 0 1 1 0 6.4 3.2 3.2 0 0 1 0-6.4zm12 0a3.2 3.2 0 1 1 0 6.4 3.2 3.2 0 0 1 0-6.4zM12 12.5a3.8 3.8 0 1 1 0 7.6 3.8 3.8 0 0 1 0-7.6z' },
  mochila: { d: 'M8 7V5a4 4 0 0 1 8 0v2h2a2 2 0 0 1 2 2v11a2 2 0 0 1-2 2H6a2 2 0 0 1-2-2V9a2 2 0 0 1 2-2zm2 0h4V5a2 2 0 0 0-4 0zM8 12h8v3H8z', pares: true },
  bandera: { d: 'M5 2h2v20H5zm3 1h11l-3 4.5 3 4.5H8z' },
  medalla: { d: 'M12 1.5l8.5 4.9v9.8L12 21.1l-8.5-4.9V6.4z' },
  dos: { d: 'M7.5 4a3.5 3.5 0 1 1 0 7 3.5 3.5 0 0 1 0-7zm9 0a3.5 3.5 0 1 1 0 7 3.5 3.5 0 0 1 0-7zM1.5 20c0-4 2.7-7 6-7s6 3 6 7zm9 0c.3-2.7 1.4-5 3.2-6.2.9-.5 1.8-.8 2.8-.8 3.3 0 6 3 6 7z' },
};

// Devuelve un elemento <svg> listo para insertar.
export function icono(nombre, clase = 'icono') {
  const datos = ICONOS[nombre] ?? ICONOS.none;
  const ns = 'http://www.w3.org/2000/svg';
  const svg = document.createElementNS(ns, 'svg');
  svg.setAttribute('viewBox', '0 0 24 24');
  svg.setAttribute('aria-hidden', 'true');
  svg.setAttribute('class', clase);
  const path = document.createElementNS(ns, 'path');
  path.setAttribute('d', datos.d);
  if (datos.trazo) {
    path.setAttribute('fill', 'none');
    path.setAttribute('stroke', 'currentColor');
    path.setAttribute('stroke-width', '2.4');
    path.setAttribute('stroke-linecap', 'round');
    path.setAttribute('stroke-linejoin', 'round');
  } else {
    path.setAttribute('fill', 'currentColor');
    if (datos.pares) path.setAttribute('fill-rule', 'evenodd');
  }
  svg.append(path);
  return svg;
}

// Arena del campo según el tipo del rival.
const ARENAS = {
  rock: 'roca', ground: 'roca', steel: 'roca',
  water: 'agua', ice: 'nieve',
  electric: 'electrico',
  grass: 'planta', bug: 'planta',
  poison: 'veneno', ghost: 'noche', dark: 'noche',
  psychic: 'psiquico', fairy: 'psiquico',
  fire: 'fuego',
  dragon: 'dragon', flying: 'dragon',
  normal: 'pradera', fighting: 'pradera',
};
export const arenaDeTipo = (tipo) => ARENAS[tipo] ?? 'pradera';
