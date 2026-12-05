// Cliente de la PokeAPI (https://pokeapi.co).
//
// Descarga un Pokémon, sus movimientos y sus sprites, y lo convierte al
// formato que espera el motor en C++. Todo se guarda en localStorage: la
// segunda vez que buscas a Pikachu ya no hace falta internet para él.

const API = 'https://pokeapi.co/api/v2';
export const MAX_ID = 1025;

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
  try { const v = localStorage.getItem('poke3:' + clave); return v ? JSON.parse(v) : null; } catch { return null; }
}
function guardar(clave, valor) {
  try { localStorage.setItem('poke3:' + clave, JSON.stringify(valor)); } catch { /* sin espacio: no pasa nada */ }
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

// --------------------------------------------------------------- listado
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

// Escoge 4 movimientos: el mejor de cada tipo del Pokémon (bonificación
// STAB) y luego los mejores de tipos distintos para cubrir más rivales.
export function elegirMovimientos(candidatos, tipos) {
  const puntaje = (m) => m.poder * (m.precision || 100) / 100 * (tipos.includes(m.tipo) ? 1.5 : 1)
    * (m.drenaje < 0 ? 0.85 : 1);
  const ordenados = [...candidatos].sort((a, b) => puntaje(b) - puntaje(a));
  const elegidos = [];
  const usar = (m) => { if (m && !elegidos.includes(m) && elegidos.length < 4) elegidos.push(m); };
  for (const t of tipos) usar(ordenados.find((m) => m.tipo === t));
  for (const m of ordenados) if (!elegidos.some((e) => e.tipo === m.tipo)) usar(m);
  for (const m of ordenados) usar(m);
  return elegidos;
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

  // Primero los movimientos que aprende subiendo de nivel; si son pocos,
  // se agregan los de MT y tutor.
  const porNivel = [];
  const otros = [];
  for (const m of p.moves) {
    const nivel = m.version_group_details.some((v) => v.move_learn_method.name === 'level-up');
    (nivel ? porNivel : otros).push(m.move.url);
  }
  let urls = porNivel.slice(0, 60);
  let movs = (await enParalelo(urls, 8, movimiento)).filter(Boolean);
  let candidatos = movs.filter((m) => m.apto);
  if (candidatos.length < 6 && otros.length) {
    const extra = (await enParalelo(otros.slice(0, 40), 8, movimiento)).filter(Boolean);
    candidatos = candidatos.concat(extra.filter((m) => m.apto));
  }
  if (candidatos.length === 0) {
    candidatos = [await movimiento(`${API}/move/33/`)]; // Placaje: todos lo merecen
    candidatos[0].apto = true;
  }
  // Sin duplicados
  candidatos = candidatos.filter((m, i, arr) => arr.findIndex((x) => x.id === m.id) === i);

  const s = Object.fromEntries(p.stats.map((x) => [x.stat.name, x.base_stat]));
  const tipos = p.types.map((t) => t.type.name);
  const anim = p.sprites.versions?.['generation-v']?.['black-white']?.animated ?? {};
  const arte = p.sprites.other?.['official-artwork']?.front_default ?? p.sprites.front_default;
  const resultado = {
    id: p.id,
    nombre: nombreBonito(p.species.name),
    tipos,
    stats: {
      ps: s.hp, ataque: s.attack, defensa: s.defense,
      ataqueEsp: s['special-attack'], defensaEsp: s['special-defense'], velocidad: s.speed,
    },
    sprites: {
      frente: anim.front_default ?? p.sprites.front_default ?? arte,
      espalda: anim.back_default ?? p.sprites.back_default ?? p.sprites.front_default ?? arte,
      arte,
      animado: Boolean(anim.front_default),
    },
    candidatos: candidatos.map(({ apto, ...resto }) => resto),
    movimientos: elegirMovimientos(candidatos, tipos).map((m) => m.id),
  };
  guardar('pk:' + p.id, resultado);
  guardar('pkn:' + p.name, resultado);
  return resultado;
}

export function idAlAzar() {
  return 1 + Math.floor(Math.random() * MAX_ID);
}

// Convierte el Pokémon al formato del servidor (solo lo que el motor usa).
export function paraServidor(pk) {
  const movs = pk.movimientos.map((id) => pk.candidatos.find((m) => m.id === id)).filter(Boolean);
  return {
    id: pk.id,
    nombre: pk.nombre,
    tipos: pk.tipos,
    stats: pk.stats,
    movimientos: movs.map(({ clave, ...m }) => m),
  };
}
