// Cliente de la PokeAPI (https://pokeapi.co).
//
// Descarga un Pokémon, sus movimientos, sprites, grito y evolución, y lo
// convierte al formato que espera el motor en C++. Todo se guarda en
// localStorage: la segunda vez que buscas a Pikachu ya no hace falta
// internet para sus datos.

const API = 'https://pokeapi.co/api/v2';
export const MAX_ID = 1025;
const VERSION_CACHE = 'v2'; // cambia si cambia el formato guardado

// Movimientos con reglas que el motor no simula (recargar, cargar un turno,
// debilitarse a sí mismo, depender de condiciones, quedar atrapado varios
// turnos). Sin esas reglas quedarían demasiado fuertes o no tendrían sentido.
const EXCLUIDOS = new Set([
  'hyper-beam', 'giga-impact', 'blast-burn', 'hydro-cannon', 'frenzy-plant', 'rock-wrecker',
  'roar-of-time', 'eternabeam', 'prismatic-laser', 'meteor-assault',
  'solar-beam', 'solar-blade', 'sky-attack', 'skull-bash', 'razor-wind', 'fly', 'dig', 'dive',
  'bounce', 'phantom-force', 'shadow-force', 'geomancy', 'freeze-shock', 'ice-burn', 'meteor-beam',
  'electro-shot', 'sky-drop',
  'explosion', 'self-destruct', 'misty-explosion', 'final-gambit',
  'dream-eater', 'sucker-punch', 'focus-punch', 'fake-out', 'first-impression', 'belch',
  'last-resort', 'synchronoise', 'burn-up', 'double-shock', 'steel-beam', 'mind-blown',
  'poltergeist', 'upper-hand', 'snore', 'spit-up', 'natural-gift', 'fling', 'future-sight',
  'doom-desire', 'outrage', 'thrash', 'petal-dance', 'raging-fury', 'uproar', 'rollout',
  'ice-ball', 'fury-cutter', 'echoed-voice', 'round', 'beat-up', 'hold-back', 'false-swipe',
  'struggle', 'retaliate', 'payback', 'assurance', 'avalanche', 'revenge', 'pursuit',
]);

// Legendarios y singulares: no aparecen como líderes ni como recompensa.
const LEGENDARIOS = new Set([
  144, 145, 146, 150, 151, 243, 244, 245, 249, 250, 251, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386,
  480, 481, 482, 483, 484, 485, 486, 487, 488, 489, 490, 491, 492, 493, 494, 638, 639, 640, 641, 642, 643,
  644, 645, 646, 647, 648, 649, 716, 717, 718, 719, 720, 721, 772, 773, 785, 786, 787, 788, 789, 790, 791,
  792, 800, 801, 802, 807, 808, 809, 888, 889, 890, 891, 892, 893, 894, 895, 896, 897, 898, 905, 1001,
  1002, 1003, 1004, 1007, 1008, 1014, 1015, 1016, 1017, 1024, 1025,
]);
export const esLegendario = (id) => LEGENDARIOS.has(id);

const NOMBRES_ESPECIALES = {
  'nidoran-f': 'Nidoran♀', 'nidoran-m': 'Nidoran♂', 'mr-mime': 'Mr. Mime', 'mime-jr': 'Mime Jr.',
  'mr-rime': 'Mr. Rime', 'farfetchd': "Farfetch'd", 'sirfetchd': "Sirfetch'd", 'ho-oh': 'Ho-Oh',
  'porygon-z': 'Porygon-Z', 'type-null': 'Código Cero', 'jangmo-o': 'Jangmo-o', 'hakamo-o': 'Hakamo-o',
  'kommo-o': 'Kommo-o', 'flabebe': 'Flabébé', 'wo-chien': 'Wo-Chien', 'chien-pao': 'Chien-Pao',
  'ting-lu': 'Ting-Lu', 'chi-yu': 'Chi-Yu',
};

export function nombreBonito(clave) {
  if (NOMBRES_ESPECIALES[clave]) return NOMBRES_ESPECIALES[clave];
  return clave.split('-').map((p) => p.charAt(0).toUpperCase() + p.slice(1)).join(' ');
}

function idDesdeUrl(url) {
  return Number(url.split('/').filter(Boolean).pop());
}

// ------------------------------------------------------------------ cache
function leer(clave) {
  try { const v = localStorage.getItem(`poke3:${VERSION_CACHE}:${clave}`); return v ? JSON.parse(v) : null; } catch { return null; }
}
function guardar(clave, valor) {
  try { localStorage.setItem(`poke3:${VERSION_CACHE}:${clave}`, JSON.stringify(valor)); } catch { /* sin espacio: no pasa nada */ }
}

async function obtener(url) {
  let r;
  try {
    r = await fetch(url);
  } catch {
    throw new Error('No hay conexión con la PokeAPI. Revisa tu internet e inténtalo de nuevo.');
  }
  if (r.status === 404) throw new Error('No existe ningún Pokémon con ese nombre o número.');
  if (!r.ok) throw new Error(`La PokeAPI respondió con un error (${r.status}). Inténtalo de nuevo en un momento.`);
  return r.json();
}

// Ejecuta fn sobre cada elemento con como mucho 'limite' peticiones a la vez,
// para no saturar la PokeAPI.
async function enParalelo(items, limite, fn) {
  const resultados = new Array(items.length);
  let siguiente = 0;
  async function trabajador() {
    while (siguiente < items.length) {
      const i = siguiente++;
      try { resultados[i] = await fn(items[i]); } catch { resultados[i] = null; }
    }
  }
  await Promise.all(Array.from({ length: Math.min(limite, items.length) }, trabajador));
  return resultados;
}

export function mezclar(lista) {
  const a = [...lista];
  for (let i = a.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [a[i], a[j]] = [a[j], a[i]];
  }
  return a;
}

// --------------------------------------------------------------- listados
export async function listaPokemon() {
  const enCache = leer('lista');
  if (enCache) return enCache;
  const datos = await obtener(`${API}/pokemon-species?limit=${MAX_ID}`);
  const lista = datos.results.map((r) => ({ id: idDesdeUrl(r.url), clave: r.name, nombre: nombreBonito(r.name) }))
    .filter((p) => p.id <= MAX_ID)
    .sort((a, b) => a.id - b.id);
  guardar('lista', lista);
  return lista;
}

// Ids de todos los Pokémon de un tipo (sin formas especiales).
export async function idsDeTipo(tipo) {
  const enCache = leer('tipo:' + tipo);
  if (enCache) return enCache;
  const datos = await obtener(`${API}/type/${tipo}`);
  const ids = datos.pokemon.map((p) => idDesdeUrl(p.pokemon.url)).filter((id) => id <= MAX_ID);
  guardar('tipo:' + tipo, ids);
  return ids;
}

// Suma de estadísticas base con una sola petición (sirve para filtrar
// candidatos antes de descargar todos sus movimientos).
export async function totalEstadisticas(id) {
  const enCache = leer('total:' + id);
  if (enCache !== null) return enCache;
  const pk = leer('pk:' + id);
  if (pk) return pk.total;
  const p = await obtener(`${API}/pokemon/${id}`);
  const total = p.stats.reduce((t, x) => t + x.base_stat, 0);
  guardar('total:' + id, total);
  return total;
}

// ----------------------------------------------------------- movimientos
async function movimiento(url) {
  const id = idDesdeUrl(url);
  const enCache = leer('mov:' + id);
  if (enCache) return enCache;
  const m = await obtener(url);
  const meta = m.meta ?? {};
  const es = m.names.find((n) => n.language.name === 'es');
  const compacto = {
    id: m.id,
    clave: m.name,
    nombre: es ? es.name : nombreBonito(m.name),
    tipo: m.type.name,
    categoria: m.damage_class?.name === 'physical' ? 'fisico' : 'especial',
    poder: m.power ?? 0,
    precision: m.accuracy ?? 0, // null = nunca falla
    pp: m.pp ?? 10,
    prioridad: m.priority ?? 0,
    nivelCritico: meta.crit_rate ?? 0,
    efecto: meta.ailment?.name ?? 'none',
    probEfecto: meta.ailment_chance ?? 0,
    drenaje: meta.drain ?? 0,
    apto: Boolean(
      m.power > 0 &&
      m.damage_class?.name !== 'status' &&
      !EXCLUIDOS.has(m.name) &&
      !meta.max_hits &&
      !['ohko', 'unique', 'force-switch'].includes(meta.category?.name),
    ),
  };
  guardar('mov:' + id, compacto);
  return compacto;
}

// Qué tan bueno es un movimiento para este Pokémon (para escoger y comparar).
export function puntaje(m, tipos) {
  return m.poder * (m.precision || 100) / 100 * (tipos.includes(m.tipo) ? 1.5 : 1) * (m.drenaje < 0 ? 0.85 : 1);
}

// Escoge 4 movimientos: el mejor de cada tipo del Pokémon (bonificación
// STAB) y luego los mejores de tipos distintos para cubrir más rivales.
export function elegirMovimientos(candidatos, tipos) {
  const ordenados = [...candidatos].sort((a, b) => puntaje(b, tipos) - puntaje(a, tipos));
  const elegidos = [];
  const usar = (m) => { if (m && !elegidos.includes(m) && elegidos.length < 4) elegidos.push(m); };
  for (const t of tipos) usar(ordenados.find((m) => m.tipo === t));
  for (const m of ordenados) if (!elegidos.some((e) => e.tipo === m.tipo)) usar(m);
  for (const m of ordenados) usar(m);
  return elegidos;
}

// Movimientos que el Pokémon ya puede saber a este nivel (por nivel; si no
// alcanza para dos, también los de MT). Nunca queda con cero.
export function disponiblesANivel(pk, nivel) {
  const porNivel = pk.candidatos.filter((m) => m.nivel !== null && m.nivel <= nivel);
  if (porNivel.length >= 2) return porNivel;
  const extra = pk.candidatos.filter((m) => m.nivel === null).sort((a, b) => a.poder - b.poder).slice(0, 2);
  const lista = porNivel.concat(extra);
  if (lista.length) return lista;
  return [...pk.candidatos].sort((a, b) => a.poder - b.poder).slice(0, 2);
}

export function movimientosParaNivel(pk, nivel) {
  return elegirMovimientos(disponiblesANivel(pk, nivel), pk.tipos);
}

// --------------------------------------------------------------- pokemon
export async function cargarPokemon(consulta) {
  const q = String(consulta).trim().toLowerCase().replace(/\s+/g, '-');
  if (!q) throw new Error('Escribe un nombre o un número.');
  if (/^\d+$/.test(q) && (Number(q) < 1 || Number(q) > MAX_ID)) {
    throw new Error(`El número debe estar entre 1 y ${MAX_ID}.`);
  }
  const enCache = /^\d+$/.test(q) ? leer('pk:' + Number(q)) : leer('pkn:' + q);
  if (enCache) return enCache;

  const p = await obtener(`${API}/pokemon/${q}`);
  if (p.id > MAX_ID) throw new Error('Ese es una forma especial. Busca la especie base.');

  // Nivel al que aprende cada movimiento (el menor entre las versiones).
  // Primero los que aprende subiendo de nivel; si son pocos, MT y tutor.
  const nivelDe = new Map();
  const porNivel = [];
  const otros = [];
  for (const m of p.moves) {
    const niveles = m.version_group_details
      .filter((v) => v.move_learn_method.name === 'level-up')
      .map((v) => v.level_learned_at);
    if (niveles.length) {
      nivelDe.set(m.move.url, Math.max(1, Math.min(...niveles)));
      porNivel.push(m.move.url);
    } else {
      otros.push(m.move.url);
    }
  }
  const movs = (await enParalelo(porNivel.slice(0, 70), 8, movimiento)).filter(Boolean)
    .map((m) => ({ ...m, nivel: nivelDe.get(`${API}/move/${m.id}/`) ?? 1 }));
  let candidatos = movs.filter((m) => m.apto);
  if (candidatos.length < 6 && otros.length) {
    const extra = (await enParalelo(otros.slice(0, 40), 8, movimiento)).filter(Boolean);
    candidatos = candidatos.concat(extra.filter((m) => m.apto).map((m) => ({ ...m, nivel: null })));
  }
  if (candidatos.length === 0) {
    const placaje = await movimiento(`${API}/move/33/`); // Placaje: todos lo merecen
    candidatos = [{ ...placaje, apto: true, nivel: 1 }];
  }
  // Sin duplicados
  candidatos = candidatos.filter((m, i, arr) => arr.findIndex((x) => x.id === m.id) === i);

  const s = Object.fromEntries(p.stats.map((x) => [x.stat.name, x.base_stat]));
  const tipos = p.types.map((t) => t.type.name);
  const anim = p.sprites.versions?.['generation-v']?.['black-white']?.animated ?? {};
  const arte = p.sprites.other?.['official-artwork'] ?? {};
  const arteNormal = arte.front_default ?? p.sprites.front_default;
  const resultado = {
    id: p.id,
    nombre: nombreBonito(p.species.name),
    tipos,
    stats: {
      ps: s.hp, ataque: s.attack, defensa: s.defense,
      ataqueEsp: s['special-attack'], defensaEsp: s['special-defense'], velocidad: s.speed,
    },
    total: p.stats.reduce((t, x) => t + x.base_stat, 0),
    expBase: Math.min(700, Math.max(1, p.base_experience ?? 100)),
    grito: p.cries?.latest ?? p.cries?.legacy ?? null,
    sprites: {
      frente: anim.front_default ?? p.sprites.front_default ?? arteNormal,
      espalda: anim.back_default ?? p.sprites.back_default ?? p.sprites.front_default ?? arteNormal,
      arte: arteNormal,
      animado: Boolean(anim.front_default),
    },
    spritesVariocolor: {
      frente: anim.front_shiny ?? p.sprites.front_shiny ?? arte.front_shiny ?? arteNormal,
      espalda: anim.back_shiny ?? p.sprites.back_shiny ?? p.sprites.front_shiny ?? arteNormal,
      arte: arte.front_shiny ?? arteNormal,
      animado: Boolean(anim.front_shiny),
    },
    candidatos: candidatos.map(({ apto, ...resto }) => resto),
    movimientos: elegirMovimientos(candidatos, tipos).map((m) => m.id),
  };
  guardar('pk:' + p.id, resultado);
  guardar('pkn:' + p.name, resultado);
  return resultado;
}

// 1 de cada 64: el mismo Pokémon con su coloración alternativa.
export const PROBABILIDAD_VARIOCOLOR = 64;
export function quizasVariocolor(pk, forzar) {
  const vario = forzar ?? Math.random() < 1 / PROBABILIDAD_VARIOCOLOR;
  if (!vario) return { ...pk, variocolor: false };
  return { ...pk, variocolor: true, sprites: pk.spritesVariocolor ?? pk.sprites };
}

// --------------------------------------------------------------- evolución
// Lee la cadena de evolución y devuelve en qué especie evoluciona y a qué
// nivel. Si la evolución real es por piedra, intercambio o amistad (que el
// juego no tiene), se usa un nivel equivalente.
export async function cargarEvolucion(id) {
  const enCache = leer('evo:' + id);
  if (enCache !== null) return enCache;
  const especie = await obtener(`${API}/pokemon-species/${id}`);
  let resultado = { nivel: 0, id: 0 };
  if (especie.evolution_chain?.url) {
    const cadena = await obtener(especie.evolution_chain.url);
    // Busca el nodo de esta especie y cuenta en qué etapa está (0, 1, 2).
    const buscar = (nodo, etapa) => {
      if (idDesdeUrl(nodo.species.url) === id) return { nodo, etapa };
      for (const hijo of nodo.evolves_to) {
        const r = buscar(hijo, etapa + 1);
        if (r) return r;
      }
      return null;
    };
    const encontrado = buscar(cadena.chain, 0);
    const opciones = (encontrado?.nodo.evolves_to ?? []).filter((h) => idDesdeUrl(h.species.url) <= MAX_ID);
    if (opciones.length) {
      // Eevee y otros con varias ramas: una al azar (como cuando no sabes qué piedra usarás)
      const destino = opciones[Math.floor(Math.random() * opciones.length)];
      const detalle = destino.evolution_details.find((d) => d.trigger?.name === 'level-up' && d.min_level)
        ?? destino.evolution_details[0];
      const nivel = detalle?.min_level ?? (encontrado.etapa === 0 ? 28 : 40);
      resultado = { nivel: Math.min(100, Math.max(2, nivel)), id: idDesdeUrl(destino.species.url) };
    }
  }
  guardar('evo:' + id, resultado);
  return resultado;
}

export function idAlAzar() {
  return 1 + Math.floor(Math.random() * MAX_ID);
}

// Convierte el Pokémon al formato del servidor (solo lo que el motor usa).
export function paraServidor(pk, movimientosIds = pk.movimientos, evolucion = null) {
  const movs = movimientosIds.map((id) => pk.candidatos.find((m) => m.id === id)).filter(Boolean);
  return {
    id: pk.id,
    nombre: pk.nombre,
    tipos: pk.tipos,
    stats: pk.stats,
    expBase: pk.expBase ?? 100,
    nivelEvolucion: evolucion?.nivel ?? 0,
    idEvolucion: evolucion?.id ?? 0,
    variocolor: Boolean(pk.variocolor),
    movimientos: movs.map(({ clave, nivel, ...m }) => m),
  };
}
