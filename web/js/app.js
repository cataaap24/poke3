// Pantallas de inicio, armado de equipo e historial. La batalla vive en
// batalla.js. Toda la lógica del juego está en el servidor C++; aquí solo
// se arma lo que se le envía y se muestra lo que responde.

import { servidor, tipoDeMotor } from './api.js';
import { listaPokemon, cargarPokemon, idAlAzar, paraServidor, quizasVariocolor, MAX_ID } from './pokeapi.js';
import { prepararAventura, abrirAventura, despuesDelCombate } from './aventura.js';
import { TIPOS, chipTipo } from './tipos.js';
import { VistaBatalla } from './batalla.js';
import { $, crear, irA, conCarga, SPRITE, ARTE } from './ui.js';
import { icono, arenaDeTipo } from './iconos.js';

const app = {
  config: null,          // { modo, dificultad, tamano, nombres: [a, b] }
  equipos: [[], []],     // Pokémon completos (con sprites y candidatos)
  editando: 0,           // qué jugador está armando su equipo
  lista: [],             // todos los Pokémon (id, nombre) para el buscador
  ficha: null,           // Pokémon que se ve en la ficha
  fichaSlot: -1,         // si la ficha es de un miembro del equipo, su posición
};

// ------------------------------------------------------------ utilidades

function mostrarError(el, mensaje) {
  el.textContent = mensaje ?? '';
  el.hidden = !mensaje;
}

// ---------------------------------------------------------------- inicio
function valorRadio(nombre) {
  return document.querySelector(`input[name="${nombre}"]:checked`)?.value;
}

function actualizarFormInicio() {
  const modo = valorRadio('modo');
  $('#campo-nombre2').hidden = modo !== 'local';
  $('#grupo-dificultad').hidden = modo !== 'cpu';
  $('#grupo-tamano').hidden = modo === 'aventura';
  $('#form-inicio button[type="submit"]').textContent = modo === 'aventura' ? 'Empezar o seguir mi aventura' : 'Armar equipos';
}

function llenarVitrina() {
  const ids = new Set();
  while (ids.size < 3) ids.add(1 + Math.floor(Math.random() * 493));
  const imgs = document.querySelectorAll('.vitrina-poke');
  [...ids].forEach((id, i) => { imgs[i].src = ARTE(id); });
  // v1 va al centro, v2 a la izquierda y v3 a la derecha: el pie los nombra como se ven
  const nombres = [...ids].map((id) => app.lista.find((p) => p.id === id)?.nombre);
  const pie = $('#vitrina-pie');
  pie.textContent = nombres.every(Boolean) ? `${nombres[1]}, ${nombres[0]} y ${nombres[2]}` : '';
  pie.hidden = !pie.textContent;
}

function enviarInicio(e) {
  e.preventDefault();
  const modo = valorRadio('modo');
  const n1 = $('#nombre1').value.trim();
  if (modo === 'aventura') {
    if (!n1) return mostrarError($('#error-inicio'), 'Escribe tu nombre para guardar la aventura.');
    mostrarError($('#error-inicio'), null);
    abrirAventura(n1).catch((err) => mostrarError($('#error-inicio'), err.message));
    return;
  }
  const n2 = modo === 'local' ? $('#nombre2').value.trim() : 'Rival';
  if (!n1 || !n2) return mostrarError($('#error-inicio'), 'Escribe un nombre para cada jugador.');
  if (n1.toLowerCase() === n2.toLowerCase()) return mostrarError($('#error-inicio'), 'Los dos jugadores necesitan nombres distintos.');
  mostrarError($('#error-inicio'), null);
  app.config = { modo, dificultad: valorRadio('dificultad'), tamano: Number(valorRadio('tamano')), nombres: [n1, n2] };
  app.equipos = [[], []];
  abrirArmador(0);
}

// --------------------------------------------------------- armar equipo
function abrirArmador(jugador) {
  app.editando = jugador;
  app.ficha = null;
  app.fichaSlot = -1;
  $('#titulo-equipo').textContent = `Equipo de ${app.config.nombres[jugador]}`;
  $('#busqueda').value = '';
  dibujarResultados();
  dibujarFicha();
  dibujarSlots();
  irA('equipo');
}

function equipoActual() { return app.equipos[app.editando]; }

function dibujarResultados() {
  const q = $('#busqueda').value.trim().toLowerCase();
  const ul = $('#resultados');
  ul.replaceChildren();
  let encontrados = app.lista;
  if (q) {
    encontrados = /^\d+$/.test(q)
      ? app.lista.filter((p) => String(p.id).startsWith(q))
      : app.lista.filter((p) => p.nombre.toLowerCase().includes(q) || p.clave.includes(q));
  }
  if (!app.lista.length && !q) {
    ul.append(crear('li', 'vacio', 'Cargando la lista de Pokémon…'));
    return;
  }
  if (!encontrados.length) {
    ul.append(crear('li', 'vacio', /^\d+$/.test(q) ? `No hay Pokémon con ese número. Van del 1 al ${MAX_ID}.` : 'Ningún Pokémon se llama así. Revisa cómo está escrito.'));
    return;
  }
  for (const p of encontrados.slice(0, 40)) {
    const li = crear('li');
    const b = crear('button', 'resultado');
    b.type = 'button';
    const img = crear('img');
    img.src = SPRITE(p.id); img.alt = ''; img.loading = 'lazy'; img.width = 48; img.height = 48;
    b.append(img, crear('span', 'numero', `#${p.id}`), crear('span', 'nombre', p.nombre));
    b.addEventListener('click', () => verPokemon(p.id));
    li.append(b);
    ul.append(li);
  }
}

async function verPokemon(id, slot = -1) {
  mostrarError($('#error-equipo'), null);
  try {
    const pk = slot >= 0 ? equipoActual()[slot] : await conCarga('Buscando en la PokeAPI…', () => cargarPokemon(id));
    // Copia: editar los movimientos en la ficha no cambia el original hasta guardar.
    app.ficha = { ...pk, movimientos: [...pk.movimientos] };
    app.fichaSlot = slot;
    dibujarFicha();
    if (window.matchMedia('(max-width: 900px)').matches) $('#ficha').scrollIntoView({ behavior: 'smooth' });
  } catch (err) {
    mostrarError($('#error-equipo'), err.message);
  }
}

const NOMBRES_STATS = [['ps', 'PS'], ['ataque', 'Ataque'], ['defensa', 'Defensa'], ['ataqueEsp', 'At. Esp.'], ['defensaEsp', 'Def. Esp.'], ['velocidad', 'Velocidad']];

function dibujarFicha() {
  const cont = $('#ficha');
  cont.replaceChildren();
  const pk = app.ficha;
  cont.classList.toggle('ficha-vacia', !pk);
  if (!pk) {
    cont.style.removeProperty('--tipo');
    cont.append(crear('p', 'vacio', 'Escoge un Pokémon de la lista para ver sus datos.'));
    return;
  }
  const color = TIPOS[pk.tipos[0]]?.color ?? '#ccc';
  cont.style.setProperty('--tipo', color);

  const cabeza = crear('div', 'ficha-cabeza');
  const arte = crear('img', 'ficha-arte');
  arte.src = pk.sprites.arte; arte.alt = pk.nombre;
  const datos = crear('div', 'ficha-datos');
  datos.append(crear('span', 'numero', `#${pk.id}`), crear('h3', null, pk.nombre));
  const tipos = crear('div', 'tipos');
  pk.tipos.forEach((t) => tipos.append(chipTipo(t)));
  datos.append(tipos);
  cabeza.append(arte, datos);
  cabeza.append(icono(pk.tipos[0], 'ficha-marca')); // dentro de la cabeza: no se sale de la franja de color

  const stats = crear('dl', 'stats');
  for (const [clave, etiqueta] of NOMBRES_STATS) {
    const v = pk.stats[clave];
    const fila = crear('div', 'stat');
    const barra = crear('div', 'stat-barra');
    const relleno = crear('div', 'stat-relleno');
    relleno.style.width = `${Math.min(100, (v / 180) * 100)}%`;
    barra.append(relleno);
    fila.append(crear('dt', null, etiqueta), crear('dd', null, String(v)), barra);
    stats.append(fila);
  }

  const movs = crear('div', 'ficha-movs');
  movs.append(crear('h4', null, 'Movimientos'));
  const opciones = [...pk.candidatos].sort((a, b) => a.nombre.localeCompare(b.nombre, 'es'));
  for (let i = 0; i < Math.min(4, pk.candidatos.length); i++) {
    const label = crear('label', 'mov-select');
    const actual = pk.candidatos.find((m) => m.id === pk.movimientos[i]);
    if (actual) label.style.setProperty('--tipo', TIPOS[actual.tipo].color);
    const sel = crear('select');
    sel.setAttribute('aria-label', `Movimiento ${i + 1}`);
    for (const m of opciones) {
      const op = crear('option', null, `${m.nombre} (${m.poder})`);
      op.value = m.id;
      op.selected = m.id === pk.movimientos[i];
      // No se puede repetir un movimiento en otro espacio
      op.disabled = pk.movimientos.includes(m.id) && m.id !== pk.movimientos[i];
      sel.append(op);
    }
    sel.addEventListener('change', () => {
      pk.movimientos[i] = Number(sel.value);
      dibujarFicha();
    });
    label.append(sel);
    if (actual) {
      const det = crear('span', 'mov-detalle',
        `${TIPOS[actual.tipo].nombre}, ${actual.categoria === 'fisico' ? 'físico' : 'especial'}, precisión ${actual.precision || 'total'}, ${actual.pp} PP`);
      label.append(det);
    }
    movs.append(label);
  }

  const acciones = crear('div', 'ficha-acciones');
  if (app.fichaSlot >= 0) {
    const guardar = crear('button', 'boton principal', 'Guardar movimientos');
    guardar.addEventListener('click', () => {
      equipoActual()[app.fichaSlot] = app.ficha;
      app.ficha = null; app.fichaSlot = -1;
      dibujarFicha(); dibujarSlots();
    });
    acciones.append(guardar);
  } else {
    const lleno = equipoActual().length >= app.config.tamano;
    const agregar = crear('button', 'boton principal', lleno ? 'Tu equipo ya está completo' : 'Agregar al equipo');
    agregar.disabled = lleno;
    agregar.addEventListener('click', () => {
      equipoActual().push(quizasVariocolor(app.ficha));
      app.ficha = null;
      dibujarFicha(); dibujarSlots();
      $('#busqueda').focus();
    });
    acciones.append(agregar);
  }
  cont.append(cabeza, stats, movs, acciones);
}

function dibujarSlots() {
  const eq = equipoActual();
  const ol = $('#slots');
  ol.replaceChildren();
  for (let i = 0; i < app.config.tamano; i++) {
    const li = crear('li', 'slot');
    const pk = eq[i];
    if (!pk) {
      li.classList.add('slot-vacio');
      li.append(crear('span', null, 'Espacio libre'));
    } else {
      li.style.setProperty('--tipo', TIPOS[pk.tipos[0]].color);
      const img = crear('img'); img.src = pk.variocolor ? pk.sprites.frente : SPRITE(pk.id); img.alt = '';
      const info = crear('div', 'slot-info');
      info.append(crear('strong', null, pk.nombre));
      if (pk.variocolor) info.append(crear('span', 'variocolor', 'Variocolor'));
      const tipos = crear('div', 'tipos'); pk.tipos.forEach((t) => tipos.append(chipTipo(t)));
      info.append(tipos);
      const botones = crear('div', 'slot-botones');
      const editar = crear('button', 'boton enlace', 'Editar');
      editar.setAttribute('aria-label', `Editar movimientos de ${pk.nombre}`);
      editar.addEventListener('click', () => verPokemon(pk.id, i));
      const quitar = crear('button', 'boton enlace', 'Quitar');
      quitar.setAttribute('aria-label', `Quitar a ${pk.nombre} del equipo`);
      quitar.addEventListener('click', () => {
        eq.splice(i, 1);
        if (app.fichaSlot === i) { app.ficha = null; app.fichaSlot = -1; }
        dibujarSlots(); dibujarFicha();
      });
      botones.append(editar, quitar);
      info.append(botones);
      li.append(img, info);
    }
    ol.append(li);
  }
  $('#conteo-equipo').textContent = `${eq.length} de ${app.config.tamano}`;
  const listo = eq.length === app.config.tamano;
  const boton = $('#equipo-listo');
  boton.disabled = !listo;
  const siguienteHumano = app.config.modo === 'local' && app.editando === 0;
  boton.textContent = siguienteHumano ? `Listo, sigue ${app.config.nombres[1]}` : '¡A luchar!';
  $('#al-azar').disabled = listo;
}

async function agregarAlAzar() {
  mostrarError($('#error-equipo'), null);
  try {
    const pk = await conCarga('Buscando un Pokémon al azar…', () => cargarPokemon(idAlAzar()));
    equipoActual().push(quizasVariocolor(pk));
    dibujarSlots(); dibujarFicha();
  } catch (err) {
    mostrarError($('#error-equipo'), err.message);
  }
}

async function equipoCPU(tamano) {
  const equipo = [];
  let intentos = 0;
  while (equipo.length < tamano && intentos++ < tamano * 3) {
    $('#cargando-texto').textContent = `El rival está armando su equipo (${equipo.length + 1} de ${tamano})…`;
    try { equipo.push(quizasVariocolor(await cargarPokemon(idAlAzar()))); } catch (err) { if (intentos > tamano * 2) throw err; }
  }
  if (equipo.length < tamano) throw new Error('No se pudo armar el equipo del rival. Revisa tu conexión.');
  return equipo;
}

async function equipoListo() {
  if (app.config.modo === 'local' && app.editando === 0) return abrirArmador(1);
  try {
    if (app.config.modo === 'cpu') {
      app.equipos[1] = await conCarga('El rival está armando su equipo…', () => equipoCPU(app.config.tamano));
    }
    await empezarBatalla();
  } catch (err) {
    mostrarError($('#error-equipo'), err.message);
  }
}

// --------------------------------------------------------------- batalla
const vista = new VistaBatalla({
  alTerminar: (accion, datos) => {
    if (accion === 'aventura') return despuesDelCombate(datos).catch((e) => alert(e.message));
    if (accion === 'revancha') return empezarBatalla().catch((e) => alert(e.message));
    if (accion === 'equipos') return abrirArmador(0);
    irA('inicio');
  },
});

async function empezarBatalla() {
  const { modo, dificultad, nombres } = app.config;
  const cuerpo = {
    modo,
    dificultad,
    jugadores: [0, 1].map((l) => ({ nombre: nombres[l], equipo: app.equipos[l].map((pk) => paraServidor(pk)) })),
  };
  const respuesta = await conCarga('Preparando el campo…', () => servidor.crearBatalla(cuerpo));
  irA('batalla');
  await vista.comenzar(respuesta, app.equipos);
}

// ------------------------------------------------------------- historial
const MODOS = { cpu: 'Contra la CPU', local: 'Dos jugadores', aventura: 'Aventura' };

async function abrirHistorial() {
  try {
    const datos = await conCarga('Cargando partidas…', () => servidor.historial());
    const tbody = $('#tabla-victorias');
    tbody.replaceChildren();
    if (!datos.jugadores.length) {
      const tr = crear('tr'); const td = crear('td', 'vacio', 'Todavía no hay partidas terminadas.'); td.colSpan = 3;
      tr.append(td); tbody.append(tr);
    }
    for (const j of [...datos.jugadores].sort((a, b) => b.victorias - a.victorias)) {
      const tr = crear('tr');
      tr.append(crear('td', null, j.nombre), crear('td', null, String(j.victorias)), crear('td', null, String(j.partidas)));
      tbody.append(tr);
    }
    const ol = $('#lista-partidas');
    ol.replaceChildren();
    if (!datos.partidas.length) ol.append(crear('li', 'vacio', 'Juega una batalla y aparecerá aquí.'));
    for (const p of datos.partidas) {
      const li = crear('li', 'partida');
      const cabeza = crear('div', 'partida-cabeza');
      cabeza.append(crear('strong', null, p.ganador === 'Empate' ? 'Empate' : `Ganó ${p.ganador}`),
        crear('span', null, `${MODOS[p.modo] ?? p.modo}, ${p.turnos} turnos, ${p.fecha}`));
      li.append(cabeza);
      for (const j of p.jugadores) {
        const fila = crear('div', 'partida-equipo');
        fila.append(crear('span', null, j.nombre));
        for (const pk of j.equipo) {
          const img = crear('img'); img.src = SPRITE(pk.id); img.alt = pk.nombre; img.title = pk.nombre;
          img.loading = 'lazy';
          if (pk.debilitado) img.classList.add('caido');
          fila.append(img);
        }
        li.append(fila);
      }
      ol.append(li);
    }
    irA('historial');
  } catch (err) {
    mostrarError($('#error-inicio'), err.message);
  }
}

// ---------------------------------------------------------------- arranque
async function iniciar() {
  const ICONOS_MODO = { cpu: 'luchar', local: 'dos', aventura: 'medalla' };
  document.querySelectorAll('input[name="modo"]').forEach((r) => {
    r.addEventListener('change', actualizarFormInicio);
    const opcion = r.closest('.opcion');
    opcion.dataset.modo = r.value;
    opcion.querySelector('span').prepend(icono(ICONOS_MODO[r.value], 'icono-modo'));
  });
  const tipos = ['fire', 'water', 'grass', 'electric', 'psychic', 'rock', 'dragon', 'ice', 'poison'];
  $('.vitrina-campo').dataset.arena = arenaDeTipo(tipos[Math.floor(Math.random() * tipos.length)]);
  actualizarFormInicio();
  $('#form-inicio').addEventListener('submit', enviarInicio);
  $('#ver-historial').addEventListener('click', abrirHistorial);
  document.querySelectorAll('[data-ir]').forEach((b) => b.addEventListener('click', () => irA(b.dataset.ir)));
  $('#busqueda').addEventListener('input', dibujarResultados);
  $('#busqueda').addEventListener('keydown', (e) => {
    if (e.key === 'Enter') {
      e.preventDefault();
      const primero = $('#resultados .resultado');
      if (primero) primero.click();
    }
  });
  $('#al-azar').addEventListener('click', agregarAlAzar);
  prepararAventura(vista);
  $('#equipo-listo').addEventListener('click', equipoListo);

  servidor.salud()
    .then(() => tipoDeMotor())
    .then((tipo) => {
      $('#motor-info').textContent = tipo === 'nativo'
        ? 'Motor C++ nativo, servido desde tu computador.'
        : 'Motor C++ compilado a WebAssembly, corriendo en tu navegador.';
    })
    .catch((err) => { $('#estado-servidor').textContent = err.message; });

  llenarVitrina();
  try {
    app.lista = await listaPokemon();
    llenarVitrina();
  } catch (err) {
    $('#estado-servidor').textContent = err.message;
  }
  if (document.querySelector('#pantalla-equipo.activa')) dibujarResultados();
}

iniciar();
