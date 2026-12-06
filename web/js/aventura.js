// Modo aventura: escoger inicial, mapa de líderes, equipo entre combates
// y la secuencia de después de cada combate (entrenamiento, movimientos
// nuevos, evoluciones y recompensa).
//
// Las reglas (experiencia, niveles, cuándo evoluciona, quién puede entrar
// al equipo) las decide el motor en C++. Este archivo arma lo que hay que
// mandarle con datos de la PokeAPI y muestra lo que responde.

import { servidor } from './api.js';
import {
  cargarPokemon, cargarEvolucion, idsDeTipo, totalEstadisticas, idAlAzar, mezclar, esLegendario,
  movimientosParaNivel, disponiblesANivel, puntaje, paraServidor, quizasVariocolor,
} from './pokeapi.js';
import { TIPOS, chipTipo } from './tipos.js';
import { $, crear, irA, conCarga, SPRITE } from './ui.js';
import { icono, arenaDeTipo } from './iconos.js';
import { sonido, botonSonido } from './sonido.js';

// Rango de estadísticas totales de los Pokémon de cada líder (y de las
// recompensas de esa etapa): mientras más lejos, más fuertes.
const RANGOS = [[180, 330], [250, 400], [300, 440], [330, 480], [380, 510], [400, 530], [430, 560], [450, 600]];

// Iniciales de cada generación (planta, fuego, agua).
const INICIALES = {
  1: [1, 4, 7], 2: [152, 155, 158], 3: [252, 255, 258], 4: [387, 390, 393], 5: [495, 498, 501],
  6: [650, 653, 656], 7: [722, 725, 728], 8: [810, 813, 816], 9: [906, 909, 912],
};

const DIFICULTADES = { facil: 'estrategia fácil', normal: 'estrategia normal', dificil: 'estrategia difícil' };

let vista = null;     // VistaBatalla compartida con el combate rápido
let estado = null;    // estado de la aventura que devuelve el servidor
let jugador = '';
let antesDelCombate = null; // niveles e ids del equipo al empezar el combate

export function prepararAventura(vistaBatalla) {
  vista = vistaBatalla;
  $('#aventura-sonido').append(botonSonido());
  $('#reiniciar-aventura').addEventListener('click', confirmarReinicio);
  const gens = $('#generaciones');
  for (const g of Object.keys(INICIALES)) {
    const label = crear('label');
    const input = crear('input');
    input.type = 'radio'; input.name = 'generacion'; input.value = g;
    label.append(input, crear('span', null, `Gen. ${g}`));
    input.addEventListener('change', () => mostrarIniciales(Number(g)));
    gens.append(label);
  }
}

// ------------------------------------------------------------------ entrada
export async function abrirAventura(nombre) {
  jugador = nombre;
  const r = await conCarga('Buscando tu aventura…', () => servidor.aventura.obtener(nombre));
  if (!r.aventura) return abrirEleccionInicial();
  estado = r.aventura;
  if (estado.enCombate) {
    // Se cerró la página a mitad de un combate: se vuelve a antes de ese combate.
    estado = (await servidor.aventura.abandonar(nombre)).aventura;
  }
  await mostrarCentro();
}

// -------------------------------------------------------- elección inicial
async function abrirEleccionInicial() {
  $('#titulo-inicial').textContent = `${jugador}, escoge a tu compañero`;
  const g = 1 + Math.floor(Math.random() * 9);
  document.querySelector(`input[name="generacion"][value="${g}"]`).checked = true;
  irA('inicial');
  await mostrarIniciales(g);
}

async function mostrarIniciales(gen) {
  const cont = $('#iniciales');
  cont.replaceChildren(crear('p', 'vacio', 'Cargando a los iniciales…'));
  try {
    const pks = await Promise.all(INICIALES[gen].map((id) => cargarPokemon(id)));
    cont.replaceChildren();
    for (const pk of pks) {
      const tarjeta = crear('div', 'inicial');
      tarjeta.style.setProperty('--tipo', TIPOS[pk.tipos[0]].color);
      const img = crear('img'); img.src = pk.sprites.arte; img.alt = '';
      const tipos = crear('div', 'tipos'); pk.tipos.forEach((t) => tipos.append(chipTipo(t)));
      const boton = crear('button', 'boton principal', `Escoger a ${pk.nombre}`);
      boton.addEventListener('click', () => escogerInicial(pk));
      tarjeta.append(img, crear('h3', null, pk.nombre), tipos, boton);
      cont.append(tarjeta);
    }
  } catch (err) {
    cont.replaceChildren(crear('p', 'error', err.message));
  }
}

async function escogerInicial(pk) {
  try {
    const r = await conCarga(`Preparando a ${pk.nombre}…`, async () => {
      const evo = await cargarEvolucion(pk.id);
      const elegido = quizasVariocolor(pk);
      const movs = movimientosParaNivel(elegido, 8).map((m) => m.id);
      return servidor.aventura.crear(jugador, [paraServidor(elegido, movs, evo)]);
    });
    estado = r.aventura;
    sonido.grito(pk.grito);
    await mostrarCentro();
  } catch (err) {
    alert(err.message);
  }
}

// ------------------------------------------------------- centro (mapa)
async function mostrarCentro() {
  $('#titulo-aventura').textContent = `Aventura de ${estado.jugador}`;
  const v = estado.victorias, d = estado.derrotas;
  $('#aventura-resumen').textContent = estado.completada
    ? `Venciste a los ${estado.etapas.length} líderes. ${v} victorias y ${d} derrotas en el camino.`
    : `Medallas: ${estado.etapa} de ${estado.etapas.length}. ${v} ${v === 1 ? 'victoria' : 'victorias'}, ${d} ${d === 1 ? 'derrota' : 'derrotas'}.`;
  dibujarRuta();
  dibujarReto();
  dibujarEquipo();
  irA('aventura');
}

function dibujarRuta() {
  const ol = $('#ruta');
  ol.replaceChildren();
  estado.etapas.forEach((e, i) => {
    const li = crear('li', i < estado.etapa ? 'parada vencida' : i === estado.etapa ? 'parada actual' : 'parada');
    li.style.setProperty('--tipo', TIPOS[e.tipo].color);
    const medalla = crear('span', 'medalla');
    medalla.setAttribute('aria-hidden', 'true');
    if (i < estado.etapa) medalla.append(icono(e.tipo, 'medalla-icono'));
    else medalla.textContent = String(i + 1);
    const info = crear('span', 'parada-info');
    info.append(crear('strong', null, e.lider), crear('span', null, `${TIPOS[e.tipo].nombre}, Nv. ${e.nivel}`));
    li.append(medalla, info);
    li.setAttribute('aria-label', `${e.lider}, ${e.titulo}, nivel ${e.nivel}${i < estado.etapa ? ', vencido' : i === estado.etapa ? ', siguiente reto' : ''}`);
    ol.append(li);
  });
}

function dibujarReto() {
  const cont = $('#reto');
  cont.replaceChildren();
  if (estado.completada) {
    cont.style.setProperty('--tipo', '#FFC93C');
    const cabeza = crear('div', 'reto-cabeza');
    cabeza.dataset.arena = 'dragon';
    cabeza.append(icono('medalla', 'reto-marca'), crear('h3', 'reto-lider', '¡Eres campeona!'));
    cont.append(cabeza,
      crear('p', null, 'Venciste a todos los líderes. Puedes empezar otra aventura con otro compañero.'));
    const nueva = crear('button', 'boton principal', 'Empezar otra aventura');
    nueva.addEventListener('click', abrirEleccionInicial);
    cont.append(nueva);
    return;
  }
  const e = estado.etapas[estado.etapa];
  cont.style.setProperty('--tipo', TIPOS[e.tipo].color);
  const cabeza = crear('div', 'reto-cabeza');
  cabeza.dataset.arena = arenaDeTipo(e.tipo);
  cabeza.append(icono(e.tipo, 'reto-marca'));
  cabeza.append(crear('p', 'reto-etiqueta', estado.etapa === estado.etapas.length - 1 ? 'Combate final' : `Reto ${estado.etapa + 1} de ${estado.etapas.length}`),
    crear('h3', 'reto-lider', e.lider));
  cont.append(cabeza);
  const tipos = crear('div', 'tipos'); tipos.append(chipTipo(e.tipo));
  cont.append(crear('p', 'reto-titulo', e.titulo), tipos,
    crear('p', 'reto-datos', `${e.tamano} Pokémon de nivel ${e.nivel}, ${DIFICULTADES[e.dificultad]}.`));
  const boton = crear('button', 'boton principal grande', `Desafiar a ${e.lider}`);
  boton.addEventListener('click', () => combatir().catch((err) => alert(err.message)));
  cont.append(boton);
}

function dibujarEquipo() {
  const ol = $('#equipo-aventura');
  ol.replaceChildren();
  estado.equipo.forEach((p, i) => {
    const li = crear('li', 'miembro-aventura');
    li.style.setProperty('--tipo', TIPOS[p.tipos[0]].color);
    const img = crear('img'); img.src = SPRITE(p.id); img.alt = '';
    cargarPokemon(p.id).then((pk) => { img.src = (p.variocolor ? pk.spritesVariocolor : pk.sprites).frente; }).catch(() => {});
    const info = crear('div', 'miembro-aventura-info');
    const linea = crear('div', 'linea-nombre');
    linea.append(crear('strong', null, p.nombre), crear('span', 'nivel', `Nv. ${p.nivel}`));
    if (p.variocolor) linea.append(crear('span', 'variocolor', 'Variocolor'));
    const tipos = crear('div', 'tipos'); p.tipos.forEach((t) => tipos.append(chipTipo(t)));
    const exp = crear('div', 'exp-barra');
    const relleno = crear('div', 'exp-relleno'); relleno.style.width = `${Math.round(p.progreso * 100)}%`;
    exp.append(relleno);
    exp.setAttribute('aria-label', `Experiencia: ${Math.round(p.progreso * 100)}% hacia el nivel ${p.nivel + 1}`);
    const movs = crear('ul', 'movs-mini');
    for (const m of p.movimientos) {
      const chip = crear('li', null, m.nombre);
      chip.style.setProperty('--tipo', TIPOS[m.tipo].color);
      movs.append(chip);
    }
    const nota = p.idEvolucion ? `Evoluciona al nivel ${p.nivelEvolucion}` : 'No evoluciona más';
    info.append(linea, tipos, exp, crear('span', 'nota-evo', nota), movs);
    const acciones = crear('div', 'miembro-aventura-acciones');
    const editar = crear('button', 'boton enlace', 'Movimientos');
    editar.addEventListener('click', () => editarMovimientos(i).catch((err) => alert(err.message)));
    acciones.append(editar);
    if (i === 0) acciones.append(crear('span', 'primero', 'Sale primero'));
    else {
      const primero = crear('button', 'boton enlace', 'Que salga primero');
      primero.addEventListener('click', async () => {
        estado = (await servidor.aventura.primero(jugador, i)).aventura;
        dibujarEquipo();
      });
      acciones.append(primero);
    }
    li.append(img, info, acciones);
    ol.append(li);
  });
}

function confirmarReinicio() {
  escena('¿Empezar de nuevo?', [crear('p', null, 'Perderás tu equipo y tus medallas. Escogerás un compañero nuevo.')], [
    { texto: 'Seguir con esta aventura', principal: true },
    { texto: 'Sí, empezar de nuevo', accion: abrirEleccionInicial },
  ]);
}

// --------------------------------------------------------- editar movimientos
async function editarMovimientos(indice) {
  const p = estado.equipo[indice];
  const pk = await conCarga('Cargando movimientos…', () => cargarPokemon(p.id));
  // Opciones: lo que la especie puede saber a su nivel + lo que ya sabe.
  const opciones = new Map();
  for (const m of disponiblesANivel(pk, p.nivel)) opciones.set(m.id, m);
  for (const m of p.movimientos) if (!opciones.has(m.id)) opciones.set(m.id, m);
  const lista = [...opciones.values()].sort((a, b) => a.nombre.localeCompare(b.nombre, 'es'));
  const elegidos = p.movimientos.map((m) => m.id);
  while (elegidos.length < Math.min(4, lista.length)) {
    const libre = lista.find((m) => !elegidos.includes(m.id));
    if (!libre) break;
    elegidos.push(libre.id);
  }

  const cuerpo = crear('div', 'editor-movs');
  cuerpo.append(crear('p', null, `Movimientos que ${p.nombre} conoce a nivel ${p.nivel}. Aprende más al subir de nivel.`));
  const selects = elegidos.map((id, i) => {
    const sel = crear('select');
    sel.setAttribute('aria-label', `Movimiento ${i + 1}`);
    for (const m of lista) {
      const op = crear('option', null, `${m.nombre} (${TIPOS[m.tipo].nombre}, ${m.poder})`);
      op.value = m.id;
      op.selected = m.id === id;
      sel.append(op);
    }
    cuerpo.append(sel);
    return sel;
  });
  const error = crear('p', 'error'); error.hidden = true;
  cuerpo.append(error);

  escena(`Movimientos de ${p.nombre}`, [cuerpo], [
    {
      texto: 'Guardar', principal: true, cerrar: false, accion: async () => {
        const ids = selects.map((s) => Number(s.value));
        if (new Set(ids).size !== ids.length) {
          error.textContent = 'No puedes repetir un movimiento.'; error.hidden = false; return;
        }
        try {
          const movs = ids.map((id) => paraEnviar(opciones.get(id)));
          estado = (await servidor.aventura.movimientos(jugador, indice, movs)).aventura;
          cerrarEscena();
          dibujarEquipo();
        } catch (err) { error.textContent = err.message; error.hidden = false; }
      },
    },
    { texto: 'Cancelar' },
  ]);
}

// Quita lo que el motor no necesita y restaura los PP al máximo.
function paraEnviar(m) {
  const { clave, nivel, ppMax, ...resto } = m;
  return { ...resto, pp: ppMax ?? m.pp };
}

// --------------------------------------------------------------- combate
async function generarRival(etapa, indiceEtapa) {
  const [min, max] = RANGOS[indiceEtapa] ?? RANGOS[RANGOS.length - 1];
  const ids = mezclar(await idsDeTipo(etapa.tipo)).filter((id) => !esLegendario(id));
  const escogidos = [];
  const sobrantes = [];
  for (const id of ids.slice(0, 40)) {
    if (escogidos.length >= etapa.tamano) break;
    try {
      const total = await totalEstadisticas(id);
      if (total >= min && total <= max) escogidos.push(id);
      else sobrantes.push({ id, distancia: total < min ? min - total : total - max });
    } catch { /* se salta */ }
  }
  // Si el tipo no tiene suficientes en el rango, los más cercanos.
  sobrantes.sort((a, b) => a.distancia - b.distancia);
  while (escogidos.length < etapa.tamano && sobrantes.length) escogidos.push(sobrantes.shift().id);

  const equipo = [];
  for (const id of escogidos) {
    $('#cargando-texto').textContent = `${etapa.lider} está preparando su equipo (${equipo.length + 1} de ${escogidos.length})…`;
    const pk = quizasVariocolor(await cargarPokemon(id));
    equipo.push(pk);
  }
  return equipo;
}

async function combatir() {
  const indiceEtapa = estado.etapa;
  const etapa = estado.etapas[indiceEtapa];
  antesDelCombate = estado.equipo.map((p) => ({ id: p.id, nivel: p.nivel }));
  const { respuesta, mios, rivales } = await conCarga(`${etapa.lider} te está esperando…`, async () => {
    const rivales = await generarRival(etapa, indiceEtapa);
    const datosRival = rivales.map((pk) => paraServidor(pk, movimientosParaNivel(pk, etapa.nivel).map((m) => m.id)));
    const mios = await Promise.all(estado.equipo.map(async (p) => quizasVariocolor(await cargarPokemon(p.id), p.variocolor)));
    const respuesta = await servidor.aventura.combate(jugador, datosRival);
    return { respuesta, mios, rivales };
  });
  irA('batalla');
  await vista.comenzar(respuesta, [mios, rivales], { aventura: true, arena: arenaDeTipo(etapa.tipo) });
}

// ---------------------------------------------------- después del combate
export async function despuesDelCombate({ resultado, aventura }) {
  if (!aventura) return abrirAventura(jugador);
  estado = aventura;
  irA('aventura');
  await mostrarCentro();

  if (resultado.entrenamientos.length) {
    const lista = crear('ul', 'lista-escena');
    for (const e of resultado.entrenamientos) {
      lista.append(crear('li', null, `${estado.equipo[e.indice].nombre} entrenó y pasó del nivel ${e.nivelAntes} al ${e.nivelDespues}.`));
    }
    await escenaEsperar('Entrenamiento', [crear('p', null, 'Los Pokémon que iban atrasados entrenaron después del combate.'), lista]);
  }

  await aprenderMovimientos();

  for (const indice of resultado.evoluciones) await evolucionar(indice);

  if (resultado.completada) {
    sonido.efecto('victoria');
    const fila = crear('div', 'salon');
    for (const p of estado.equipo) {
      const img = crear('img'); img.src = SPRITE(p.id); img.alt = p.nombre; img.title = `${p.nombre}, nivel ${p.nivel}`;
      fila.append(img);
    }
    await escenaEsperar('¡Completaste la aventura!', [crear('p', null, `Venciste a los ${estado.etapas.length} líderes. Este es tu equipo campeón.`), fila]);
  }

  if (estado.recompensaPendiente) await ofrecerRecompensa();
  await mostrarCentro();
}

// Aprende los movimientos nuevos de los Pokémon que subieron de nivel.
async function aprenderMovimientos() {
  const mensajes = [];
  for (let i = 0; i < estado.equipo.length; i++) {
    const p = estado.equipo[i];
    const antes = antesDelCombate?.[i];
    if (!antes || antes.id !== p.id || p.nivel <= antes.nivel) continue;
    const pk = await cargarPokemon(p.id);
    const r = mejorarMovimientos(pk, p, antes.nivel);
    if (r.mensajes.length) {
      estado = (await servidor.aventura.movimientos(jugador, i, r.lista)).aventura;
      mensajes.push(...r.mensajes);
    }
  }
  if (mensajes.length) {
    const lista = crear('ul', 'lista-escena');
    mensajes.forEach((m) => lista.append(crear('li', null, m)));
    await escenaEsperar('Movimientos nuevos', [lista]);
  }
}

// Agrega los movimientos aprendidos entre 'desdeNivel' y el nivel actual.
// Si ya sabe cuatro, reemplaza al más débil solo si el nuevo es mejor.
function mejorarMovimientos(pk, p, desdeNivel) {
  const conocidos = new Set(p.movimientos.map((m) => m.id));
  const nuevos = pk.candidatos
    .filter((m) => m.nivel !== null && m.nivel > desdeNivel && m.nivel <= p.nivel && !conocidos.has(m.id))
    .sort((a, b) => puntaje(b, p.tipos) - puntaje(a, p.tipos))
    .slice(0, 3);
  const lista = p.movimientos.map(paraEnviar);
  const mensajes = [];
  for (const m of nuevos) {
    if (lista.length < 4) {
      lista.push(paraEnviar(m));
      mensajes.push(`${p.nombre} aprendió ${m.nombre}.`);
      continue;
    }
    let peor = 0;
    lista.forEach((x, k) => { if (puntaje(x, p.tipos) < puntaje(lista[peor], p.tipos)) peor = k; });
    if (puntaje(m, p.tipos) > puntaje(lista[peor], p.tipos) * 1.1) {
      mensajes.push(`${p.nombre} olvidó ${lista[peor].nombre} y aprendió ${m.nombre}.`);
      lista[peor] = paraEnviar(m);
    }
  }
  return { lista, mensajes };
}

async function evolucionar(indice) {
  const p = estado.equipo[indice];
  const [actual, destino] = await conCarga('Algo está pasando…', () => Promise.all([cargarPokemon(p.id), cargarPokemon(p.idEvolucion)]));
  const vieja = quizasVariocolor(actual, p.variocolor);
  const nueva = quizasVariocolor(destino, p.variocolor);

  // Animación: la silueta alterna entre las dos especies cada vez más rápido.
  const img = crear('img', 'evo-sprite');
  img.src = vieja.sprites.frente; img.alt = '';
  const texto = crear('p', 'evo-texto', `¿Qué? ¡${p.nombre} está evolucionando!`);
  escena('', [crear('div', 'evo-escenario', ''), texto], [], 'escena-evolucion');
  $('#escena-cuerpo .evo-escenario').append(img);
  sonido.grito(vieja.grito);
  sonido.efecto('evolucion');
  const reducido = window.matchMedia('(prefers-reduced-motion: reduce)').matches;
  if (!reducido) {
    img.classList.add('silueta');
    let pausa = 420;
    for (let i = 0; i < 10; i++) {
      await new Promise((r) => setTimeout(r, pausa));
      img.src = (i % 2 ? vieja : nueva).sprites.frente;
      pausa = Math.max(90, pausa * 0.78);
    }
  }
  const evo = await cargarEvolucion(destino.id);
  const datos = paraServidor(nueva, [], evo);
  datos.movimientos = p.movimientos.map(paraEnviar);
  estado = (await servidor.aventura.evolucionar(jugador, indice, datos)).aventura;
  img.src = nueva.sprites.frente;
  img.classList.remove('silueta');
  img.animate?.([{ filter: 'brightness(3)' }, { filter: 'brightness(1)' }], { duration: 600 });
  sonido.grito(nueva.grito);
  texto.textContent = `¡Felicidades! ¡${p.nombre} evolucionó en ${estado.equipo[indice].nombre}!`;

  // La especie nueva puede saber movimientos que la anterior no tenía.
  const r = mejorarMovimientos(destino, estado.equipo[indice], 0);
  if (r.mensajes.length) {
    estado = (await servidor.aventura.movimientos(jugador, indice, r.lista)).aventura;
    texto.textContent += ` ${r.mensajes.join(' ')}`;
  }
  await new Promise((resolver) => ponerBotones([{ texto: 'Continuar', principal: true, accion: resolver }]));
}

async function ofrecerRecompensa() {
  const [min, max] = RANGOS[Math.min(estado.etapa, RANGOS.length - 1)];
  const enEquipo = new Set(estado.equipo.map((p) => p.id));
  const opciones = await conCarga('Buscando Pokémon que quieran unirse…', async () => {
    const ids = new Set();
    let intentos = 0;
    while (ids.size < 3 && intentos++ < 60) {
      const id = idAlAzar();
      if (esLegendario(id) || enEquipo.has(id) || ids.has(id)) continue;
      try {
        const total = await totalEstadisticas(id);
        if (total >= min - 40 && total <= max - 20) ids.add(id);
      } catch { /* se salta */ }
    }
    return Promise.all([...ids].map(async (id) => quizasVariocolor(await cargarPokemon(id))));
  });

  const nivel = estado.nivelRecompensa;
  const cont = crear('div', 'recompensas');
  const elegido = await new Promise((resolver) => {
    for (const pk of opciones) {
      const b = crear('button', 'recompensa');
      b.style.setProperty('--tipo', TIPOS[pk.tipos[0]].color);
      const img = crear('img'); img.src = pk.sprites.arte; img.alt = '';
      const tipos = crear('span', 'tipos'); pk.tipos.forEach((t) => tipos.append(chipTipo(t)));
      b.append(img, crear('strong', null, pk.nombre), tipos);
      if (pk.variocolor) b.append(crear('span', 'variocolor', 'Variocolor'));
      b.addEventListener('click', () => resolver(pk));
      cont.append(b);
    }
    escena('Alguien quiere unirse a tu equipo', [crear('p', null, `Escoge uno. Llegará a nivel ${nivel}.`), cont],
      [{ texto: 'No, gracias', accion: () => resolver(null) }]);
  });
  cerrarEscena();
  if (!elegido) {
    estado = (await servidor.aventura.recompensa(jugador, null)).aventura;
    return;
  }
  estado = await conCarga(`${elegido.nombre} se está uniendo…`, async () => {
    const evo = await cargarEvolucion(elegido.id);
    const movs = movimientosParaNivel(elegido, nivel).map((m) => m.id);
    return (await servidor.aventura.recompensa(jugador, paraServidor(elegido, movs, evo))).aventura;
  });
  sonido.grito(elegido.grito);
}

// ------------------------------------------------------------ escenas
// Ventana a pantalla completa con título, contenido y botones.
function escena(titulo, contenido, botones, clase = '') {
  const e = $('#escena');
  e.className = `escena ${clase}`;
  $('#escena-titulo').textContent = titulo;
  $('#escena-titulo').hidden = !titulo;
  $('#escena-cuerpo').replaceChildren(...contenido);
  ponerBotones(botones);
  e.hidden = false;
}

function ponerBotones(botones) {
  const cont = $('#escena-botones');
  cont.replaceChildren();
  for (const b of botones) {
    const el = crear('button', `boton ${b.principal ? 'principal' : ''}`, b.texto);
    el.addEventListener('click', () => {
      if (b.cerrar !== false) cerrarEscena();
      b.accion?.();
    });
    cont.append(el);
  }
  cont.querySelector('button')?.focus();
}

function cerrarEscena() { $('#escena').hidden = true; }

function escenaEsperar(titulo, contenido) {
  return new Promise((resolver) => escena(titulo, contenido, [{ texto: 'Continuar', principal: true, accion: resolver }]));
}
