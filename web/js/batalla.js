// Pantalla de batalla.
//
// El servidor devuelve una lista de eventos por turno ("Pikachu usó
// Impactrueno", "Squirtle perdió PS", "¡Es súper eficaz!"...). Esta vista los
// reproduce uno por uno con animaciones y, al terminar, sincroniza todo con
// el estado real que también mandó el servidor.

import { servidor } from './api.js';
import { TIPOS, ESTADOS, efectividad, textoEfectividad, chipTipo } from './tipos.js';
import { $, crear, movimientoReducido } from './ui.js';
import { sonido, botonSonido } from './sonido.js';
import { icono, arenaDeTipo } from './iconos.js';

const esperar = (ms) => new Promise((r) => setTimeout(r, ms));

const OBJETIVO_OBJETO = {
  superpocion: (p) => p.vida > 0 && p.vida < p.vidaMax,
  hiperpocion: (p) => p.vida > 0 && p.vida < p.vidaMax,
  revivir: (p) => p.vida === 0,
  cura_total: (p) => p.vida > 0 && p.estado !== 'none',
};

export class VistaBatalla {
  constructor({ alTerminar }) {
    this.alTerminar = alTerminar;
    this.panel = $('#panel');
    this.texto = $('#texto-dialogo');
    this.campo = $('#campo');
    this.saltar = false;
    $('#dialogo').addEventListener('click', () => { this.saltar = true; });
    $('#vs').addEventListener('click', () => { this.saltar = true; });
    document.addEventListener('keydown', (e) => {
      if (e.key === ' ' && document.querySelector('#pantalla-batalla.activa') && this.animando) {
        e.preventDefault();
        this.saltar = true;
      }
    });
    $('#ver-registro').before(botonSonido());
    $('#ver-registro').addEventListener('click', () => {
      const r = $('#registro');
      r.hidden = !r.hidden;
      $('#ver-registro').setAttribute('aria-expanded', String(!r.hidden));
      $('#ver-registro').textContent = r.hidden ? 'Registro' : 'Ocultar registro';
    });
  }

  // =================================================================
  // Inicio
  // =================================================================
  // opciones.aventura = true en el modo aventura (barra de experiencia y
  // final distinto).
  async comenzar(respuesta, equipos, opciones = {}) {
    this.equipos = equipos;
    this.estado = respuesta.estado;
    this.aventura = Boolean(opciones.aventura);
    this.resultado = null;
    this.estadoAventura = null;
    this.niveles = [0, 1].map((l) => this.estado.jugadores[l].equipo.map((p) => p.nivel));
    this.progresos = [0, 1].map((l) => this.estado.jugadores[l].equipo.map((p) => p.progreso ?? 0));
    $('#campo').classList.toggle('con-experiencia', this.aventura);
    this.id = this.estado.id;
    this.ultimoActor = undefined;
    this.abajo = 0;
    this.vista = [0, 1].map(() => ({ indice: -1, vida: 0, vidaMax: 1, estado: 'none' }));
    this.estados = [0, 1].map((l) => this.estado.jugadores[l].equipo.map(() => 'none'));
    this.caidos = [new Set(), new Set()];
    $('#lista-registro').replaceChildren();
    $('#registro').hidden = true;
    $('#cortina').hidden = true;
    $('#turno').textContent = 'Comienza el combate';
    for (const l of [0, 1]) {
      const s = this.sprite(l);
      s.style.visibility = 'hidden';
      s.getAnimations().forEach((a) => a.cancel());
      this.caja(l).classList.add('oculta');
    }
    this.dibujarPanel('espera');
    // La arena cambia segun el tipo del primer Pokemon rival (o del lider).
    this.campo.dataset.arena = opciones.arena ?? arenaDeTipo(this.estado.jugadores[1].equipo[0].tipos[0]);
    await this.introVS();
    await this.reproducir(respuesta.eventos);
    this.sincronizar();
    this.siguientePaso();
  }

  // Pantalla "VS" al empezar: cada entrenador entra desde su lado con su
  // primer Pokemon. Clic o espacio para saltarla.
  async introVS() {
    if (movimientoReducido()) return;
    const vs = $('#vs');
    this.animando = true; // la barra espaciadora tambien la salta
    const rival = this.estado.jugadores[1].equipo[0];
    vs.style.setProperty('--color-rival', (TIPOS[rival.tipos[0]] ?? TIPOS.none).color);
    vs.style.setProperty('--color-mio', this.esCPU() ? '#FFC93C' : (TIPOS[this.estado.jugadores[0].equipo[0].tipos[0]] ?? TIPOS.none).color);
    [0, 1].forEach((l) => {
      const lado = vs.querySelector(`.vs-lado-${l}`);
      lado.querySelector('img').src = this.equipos[l][0].sprites.arte;
      lado.querySelector('.vs-nombre').textContent = this.jugador(l).nombre;
      lado.querySelector('.vs-pokemon').textContent = this.equipos[l][0].nombre;
    });
    vs.hidden = false;
    this.saltar = false;
    const opc = { duration: 420, easing: 'cubic-bezier(.2,.9,.25,1)', fill: 'both' };
    const entradas = [
      vs.querySelector('.vs-lado-0').animate([{ transform: 'translateX(-105%)' }, { transform: 'translateX(0)' }], opc),
      vs.querySelector('.vs-lado-1').animate([{ transform: 'translateX(105%)' }, { transform: 'translateX(0)' }], opc),
      vs.querySelector('.vs-letras').animate([{ transform: 'scale(3) rotate(-12deg)', opacity: 0 }, { transform: 'scale(1) rotate(-6deg)', opacity: 1 }],
        { duration: 320, delay: 300, easing: 'cubic-bezier(.3,1.6,.5,1)', fill: 'both' }),
    ];
    sonido.efecto('ataque');
    await Promise.all(entradas.map((a) => a.finished.catch(() => {})));
    const fin = performance.now() + 1100;
    while (performance.now() < fin && !this.saltar) await esperar(30);
    await vs.animate([{ opacity: 1 }, { opacity: 0 }], { duration: 260, fill: 'forwards' }).finished.catch(() => {});
    vs.hidden = true;
    vs.getAnimations({ subtree: true }).forEach((a) => a.cancel());
    this.saltar = false;
    this.animando = false;
  }

  // Numero que salta sobre el Pokemon (dano o curacion).
  mostrarNumero(l, texto, clase) {
    if (movimientoReducido()) return;
    const puesto = this.sprite(l).parentElement;
    const n = crear('span', `numero-flotante ${clase}`, texto);
    puesto.append(n);
    n.animate([
      { transform: 'translate(-50%, 0) scale(.6)', opacity: 0 },
      { transform: 'translate(-50%, -26px) scale(1.15)', opacity: 1, offset: 0.25 },
      { transform: 'translate(-50%, -54px) scale(1)', opacity: 0 },
    ], { duration: 1100, easing: 'ease-out' }).finished.finally(() => n.remove());
  }

  // El lado que se ve abajo (de espaldas) es "abajo". Contra la CPU siempre
  // es el jugador 1; en dos jugadores cambia al de quien le toca escoger.
  pos(l) { return l === this.abajo ? 0 : 1; }
  sprite(l) { return $(`#sprite-${this.pos(l)}`); }
  caja(l) { return $(`#info-${this.pos(l)}`); }

  jugador(l) { return this.estado.jugadores[l]; }
  datos(l, i) { return this.estado.jugadores[l].equipo[i]; }
  esCPU() { return this.estado.modo === 'cpu'; }

  // =================================================================
  // Reproducción de eventos
  // =================================================================
  async reproducir(eventos) {
    this.animando = true;
    try {
      for (const e of eventos) await this.mostrarEvento(e);
    } finally {
      this.animando = false;
    }
  }

  async mostrarEvento(e) {
    switch (e.tipo) {
      case 'turno':
        $('#turno').textContent = e.texto;
        this.agregarRegistro(e.texto, 'separador');
        return;
      case 'cambio':
        this.vista[e.lado] = { indice: e.indice, vida: e.vida, vidaMax: e.vidaMax, estado: this.estados[e.lado][e.indice] };
        this.ponerSprite(e.lado);
        this.actualizarInfo(e.lado, false);
        {
          const pk = this.equipos[e.lado][e.indice];
          sonido.grito(pk?.grito);
          const entrada = this.animEntrar(e.lado).then(() => (pk?.variocolor ? this.animVariocolor(e.lado) : null));
          await Promise.all([entrada, this.decir(e.texto)]);
        }
        return;
      case 'ataque':
        await this.decir(e.texto, 250);
        sonido.efecto('ataque');
        await this.animAtaque(e.lado, e.tipoMovimiento);
        return;
      case 'danio': {
        const v = this.vista[e.lado];
        const perdido = Math.max(0, v.vida - e.vida);
        v.vida = e.vida;
        if (perdido > 0) this.mostrarNumero(e.lado, `-${perdido}`, e.critico ? 'critico' : e.efectividad > 1 ? 'super' : '');
        if (e.critico) setTimeout(() => this.mostrarNumero(e.lado, '¡Crítico!', 'aviso'), 180);
        sonido.efecto(e.efectividad > 1 ? 'superEficaz' : e.efectividad < 1 ? 'pocoEficaz' : 'golpe');
        const golpe = this.animGolpe(e.lado, e.efectividad > 1 || e.critico);
        this.actualizarInfo(e.lado, true);
        await golpe;
        await esperar(movimientoReducido() ? 0 : 450);
        if (e.texto) await this.decir(e.texto);
        return;
      }
      case 'curacion':
        if (this.caidos[e.lado].has(e.indice) && e.vida > 0) this.caidos[e.lado].delete(e.indice);
        if (this.vista[e.lado].indice === e.indice) {
          const ganado = e.vida - this.vista[e.lado].vida;
          this.vista[e.lado].vida = e.vida;
          if (ganado > 0) this.mostrarNumero(e.lado, `+${ganado}`, 'cura');
          this.actualizarInfo(e.lado, true);
          this.animBrillo(e.lado, '#5fd38d');
        }
        sonido.efecto('curar');
        this.dibujarPuntos(e.lado);
        await this.decir(e.texto);
        return;
      case 'estado':
        if (e.indice !== undefined) this.estados[e.lado][e.indice] = e.detalle ?? 'none';
        if (this.vista[e.lado].indice === e.indice) {
          this.vista[e.lado].estado = e.detalle ?? 'none';
          this.actualizarInfo(e.lado, false);
          if (ESTADOS[e.detalle]) this.animBrillo(e.lado, ESTADOS[e.detalle].color);
        }
        if (ESTADOS[e.detalle]) sonido.efecto('estado');
        await this.decir(e.texto);
        return;
      case 'debilitado':
        this.caidos[e.lado].add(e.indice);
        this.dibujarPuntos(e.lado);
        sonido.grito(this.equipos[e.lado][e.indice]?.grito, 0.75);
        sonido.efecto('debilitado');
        await Promise.all([this.animCaer(e.lado), this.decir(e.texto)]);
        return;
      case 'experiencia':
        if (this.vista[e.lado].indice === e.indice) {
          sonido.efecto('experiencia');
          await Promise.all([this.llenarExperiencia(e.lado, e.progreso), this.decir(e.texto)]);
        } else {
          await this.decir(e.texto, 350);
        }
        this.progresos[e.lado][e.indice] = e.progreso;
        return;
      case 'nivel':
        this.niveles[e.lado][e.indice] = e.nivel;
        this.progresos[e.lado][e.indice] = e.progreso;
        sonido.efecto('nivel');
        if (this.vista[e.lado].indice === e.indice) {
          this.vista[e.lado].vida = e.vida;
          this.vista[e.lado].vidaMax = e.vidaMax;
          this.actualizarInfo(e.lado, true);
          this.animBrillo(e.lado, '#FFC93C');
          const relleno = this.caja(e.lado).querySelector('.exp-relleno');
          if (relleno) { relleno.classList.add('sin-transicion'); relleno.style.width = '0%'; void relleno.offsetWidth; }
          await Promise.all([this.llenarExperiencia(e.lado, e.progreso), this.decir(e.texto, 900)]);
        } else {
          await this.decir(e.texto, 700);
        }
        return;
      case 'fallo':
        sonido.efecto('fallo');
        await this.decir(e.texto);
        return;
      case 'fin': {
        const gane = this.esCPU() ? e.lado === 0 : e.lado !== 2;
        sonido.efecto(gane ? 'victoria' : 'derrota');
        await this.decir(e.texto, 900);
        return;
      }
      default: // inicio, mensaje, fallo, objeto
        await this.decir(e.texto);
    }
  }

  // Escribe el texto letra por letra. Clic o espacio para adelantar.
  async decir(texto, pausa = 650) {
    if (!texto) return;
    this.agregarRegistro(texto);
    this.texto.classList.remove('error');
    this.saltar = false;
    if (movimientoReducido()) {
      this.texto.textContent = texto;
    } else {
      for (let i = 1; i <= texto.length; i++) {
        if (this.saltar) break;
        this.texto.textContent = texto.slice(0, i);
        await esperar(14);
      }
      this.texto.textContent = texto;
    }
    const fin = performance.now() + pausa;
    this.saltar = false;
    $('#dialogo').classList.add('esperando');
    while (performance.now() < fin && !this.saltar) await esperar(30);
    $('#dialogo').classList.remove('esperando');
    this.saltar = false;
  }

  agregarRegistro(texto, clase) {
    const li = crear('li', clase, texto);
    const ol = $('#lista-registro');
    ol.append(li);
    ol.scrollTop = ol.scrollHeight;
  }

  // =================================================================
  // Dibujo del campo
  // =================================================================
  ponerSprite(l) {
    const v = this.vista[l];
    const pk = this.equipos[l][v.indice];
    const img = this.sprite(l);
    const src = this.pos(l) === 0 ? pk.sprites.espalda : pk.sprites.frente;
    img.src = src;
    img.alt = pk.nombre;
    img.classList.toggle('arte', src === pk.sprites.arte);
    img.style.visibility = 'visible';
  }

  actualizarInfo(l, animar) {
    const v = this.vista[l];
    if (v.indice < 0) return;
    const d = this.datos(l, v.indice);
    const caja = this.caja(l);
    caja.classList.remove('oculta');
    caja.querySelector('.info-nombre').textContent = d.nombre;
    caja.querySelector('.info-nivel').textContent = `Nv. ${this.niveles?.[l]?.[v.indice] ?? d.nivel}`;
    const exp = caja.querySelector('.exp-relleno');
    if (exp) {
      exp.classList.add('sin-transicion');
      exp.style.width = `${Math.round((this.progresos?.[l]?.[v.indice] ?? 0) * 100)}%`;
    }
    const tipos = caja.querySelector('.info-tipos');
    tipos.replaceChildren(...d.tipos.map(chipTipo));
    const fraccion = Math.max(0, v.vida / v.vidaMax);
    const relleno = caja.querySelector('.vida-relleno');
    relleno.classList.toggle('sin-transicion', !animar);
    relleno.style.width = `${fraccion * 100}%`;
    relleno.dataset.nivel = fraccion > 0.5 ? 'alta' : fraccion > 0.2 ? 'media' : 'baja';
    const est = caja.querySelector('.info-estado');
    const e = ESTADOS[v.estado];
    est.textContent = e ? e.nombre : '';
    est.hidden = !e;
    if (e) est.style.setProperty('--estado', e.color);
    const numeros = caja.querySelector('.info-numeros');
    if (numeros) numeros.textContent = `${v.vida} / ${v.vidaMax}`;
    caja.querySelector('.vida').setAttribute('aria-label', `${d.nombre}: ${v.vida} de ${v.vidaMax} PS`);
    this.dibujarPuntos(l);
  }

  // Llena la barra de experiencia hasta 'progreso' (0..1).
  async llenarExperiencia(l, progreso) {
    const relleno = this.caja(l).querySelector('.exp-relleno');
    if (!relleno || !this.aventura) return;
    relleno.classList.remove('sin-transicion');
    relleno.style.width = `${Math.round(progreso * 100)}%`;
    await esperar(movimientoReducido() ? 0 : 750);
  }

  // Un punto por cada Pokémon del equipo: lleno si sigue en pie.
  dibujarPuntos(l) {
    const cont = this.caja(l).querySelector('.info-equipo');
    if (!cont) return;
    const total = this.jugador(l).equipo.length;
    cont.replaceChildren();
    for (let i = 0; i < total; i++) {
      const p = crear('span', this.caidos[l].has(i) ? 'punto caido' : 'punto');
      cont.append(p);
    }
    cont.setAttribute('aria-label', `${total - this.caidos[l].size} de ${total} Pokémon en pie`);
  }

  sincronizar() {
    for (const l of [0, 1]) {
      const j = this.jugador(l);
      const p = j.equipo[j.activo];
      j.equipo.forEach((pk, i) => {
        this.estados[l][i] = pk.estado;
        if (this.niveles) this.niveles[l][i] = pk.nivel;
        if (this.progresos) this.progresos[l][i] = pk.progreso ?? 0;
        if (pk.vida === 0) this.caidos[l].add(i); else this.caidos[l].delete(i);
      });
      const cambio = this.vista[l].indice !== j.activo;
      this.vista[l] = { indice: j.activo, vida: p.vida, vidaMax: p.vidaMax, estado: p.estado };
      if (cambio) this.ponerSprite(l);
      this.sprite(l).style.visibility = p.vida > 0 ? 'visible' : 'hidden';
      this.actualizarInfo(l, false);
    }
  }

  // =================================================================
  // Animaciones (se omiten si el sistema pide reducir movimiento)
  // =================================================================
  animar(el, frames, opciones) {
    if (movimientoReducido()) return Promise.resolve();
    return el.animate(frames, opciones).finished.catch(() => {});
  }

  animEntrar(l) {
    const img = this.sprite(l);
    return this.animar(img, [
      { transform: 'scale(0.2)', opacity: 0, filter: 'brightness(3)' },
      { transform: 'scale(1)', opacity: 1, filter: 'brightness(1)' },
    ], { duration: 420, easing: 'cubic-bezier(.2,.9,.3,1.3)' });
  }

  async animAtaque(l, tipo) {
    const img = this.sprite(l);
    const abajo = this.pos(l) === 0;
    const dx = abajo ? 46 : -46;
    const dy = abajo ? -26 : 18;
    const destello = $('#destello');
    destello.style.setProperty('--tipo', (TIPOS[tipo] ?? TIPOS.none).color);
    destello.dataset.objetivo = String(this.pos(1 - l));
    await this.animar(img, [
      { transform: 'translate(0, 0)' },
      { transform: `translate(${dx}px, ${dy}px)`, offset: 0.45 },
      { transform: 'translate(0, 0)' },
    ], { duration: 340, easing: 'ease-out' });
    await this.animar(destello, [{ opacity: 0 }, { opacity: 0.85 }, { opacity: 0 }], { duration: 380 });
  }

  animGolpe(l, fuerte) {
    const img = this.sprite(l);
    const parpadeo = this.animar(img, [{ opacity: 1 }, { opacity: 0.1 }, { opacity: 1 }, { opacity: 0.1 }, { opacity: 1 }],
      { duration: 420 });
    if (!fuerte) return parpadeo;
    const temblor = this.animar(this.campo, [
      { transform: 'translate(0,0)' }, { transform: 'translate(-8px, 2px)' }, { transform: 'translate(7px, -2px)' },
      { transform: 'translate(-5px, 1px)' }, { transform: 'translate(0,0)' },
    ], { duration: 360 });
    return Promise.all([parpadeo, temblor]);
  }

  // Destellos de estrellas alrededor de un Pokémon variocolor.
  async animVariocolor(l) {
    sonido.efecto('brillo');
    const puesto = this.sprite(l).parentElement;
    for (let i = 0; i < 6; i++) {
      const estrella = crear('span', 'estrella');
      estrella.style.left = `${20 + Math.random() * 60}%`;
      estrella.style.top = `${10 + Math.random() * 50}%`;
      estrella.style.animationDelay = `${i * 70}ms`;
      puesto.append(estrella);
      setTimeout(() => estrella.remove(), 1200);
    }
    await esperar(movimientoReducido() ? 0 : 600);
  }

  animBrillo(l, color) {
    const img = this.sprite(l);
    return this.animar(img, [
      { filter: 'drop-shadow(0 0 0 transparent)' },
      { filter: `drop-shadow(0 0 14px ${color}) brightness(1.25)` },
      { filter: 'drop-shadow(0 0 0 transparent)' },
    ], { duration: 650 });
  }

  async animCaer(l) {
    const img = this.sprite(l);
    await this.animar(img, [
      { transform: 'translateY(0)', opacity: 1 },
      { transform: 'translateY(60px)', opacity: 0 },
    ], { duration: 500, easing: 'ease-in' });
    img.style.visibility = 'hidden';
  }

  // =================================================================
  // Turnos y panel de acciones
  // =================================================================
  siguientePaso() {
    if (this.estado.fase === 'terminada') return this.mostrarFin();
    const humanos = [0, 1].filter((l) => !this.jugador(l).cpu);
    const reemplazo = humanos.find((l) => this.jugador(l).necesitaReemplazo);
    if (reemplazo !== undefined) return this.turnoDe(reemplazo, () => this.dibujarPanel('pokemon', reemplazo, { forzado: true }));
    const accion = humanos.find((l) => this.jugador(l).necesitaAccion);
    if (accion !== undefined) return this.turnoDe(accion, () => this.dibujarPanel('menu', accion));
    this.dibujarPanel('espera');
  }

  // En el modo de dos jugadores, antes de cambiar de jugador se tapa la
  // pantalla para que el otro no vea lo que se escogió.
  turnoDe(l, mostrar) {
    if (this.esCPU() || this.ultimoActor === undefined || this.ultimoActor === l) {
      this.ultimoActor = l;
      return mostrar();
    }
    this.ultimoActor = l;
    const nombre = this.jugador(l).nombre;
    this.dibujarPanel('espera');
    this.cortina(`Turno de ${nombre}`, `Pásale el teclado a ${nombre}. Así nadie ve lo que escoge el otro.`, [
      { texto: `Soy ${nombre}, continuar`, principal: true, accion: async () => { await this.girarA(l); mostrar(); } },
    ]);
  }

  // Gira el campo para que el jugador 'l' vea a su Pokémon abajo.
  async girarA(l) {
    if (this.abajo === l) return;
    const reducido = movimientoReducido();
    if (!reducido) {
      await this.campo.animate(
        [{ transform: 'perspective(1400px) rotateY(0deg)' }, { transform: 'perspective(1400px) rotateY(90deg)' }],
        { duration: 260, easing: 'ease-in' },
      ).finished;
    }
    this.abajo = l;
    this.redibujarLados();
    if (!reducido) {
      await this.campo.animate(
        [{ transform: 'perspective(1400px) rotateY(-90deg)' }, { transform: 'perspective(1400px) rotateY(0deg)' }],
        { duration: 300, easing: 'ease-out' },
      ).finished;
    }
  }

  redibujarLados() {
    for (const l of [0, 1]) {
      const v = this.vista[l];
      if (v.indice < 0) continue;
      this.ponerSprite(l);
      this.sprite(l).style.visibility = v.vida > 0 ? 'visible' : 'hidden';
      this.actualizarInfo(l, false);
    }
  }

  pregunta(l) {
    const pk = this.datos(l, this.jugador(l).activo);
    return this.esCPU() ? `¿Qué hará ${pk.nombre}?` : `${this.jugador(l).nombre}, ¿qué hará ${pk.nombre}?`;
  }

  dibujarPanel(modo, l, opciones = {}) {
    const p = this.panel;
    p.replaceChildren();
    p.dataset.modo = modo;
    if (modo === 'espera') {
      const texto = this.estado?.fase === 'terminada' ? 'Combate terminado.' : 'Esperando…';
      p.append(crear('p', 'panel-espera', texto));
      return;
    }
    if (modo === 'menu') {
      this.texto.classList.remove('error');
      this.texto.textContent = this.pregunta(l);
      const botones = [
        ['Luchar', 'luchar', 'accion-luchar', () => this.dibujarPanel('luchar', l)],
        ['Pokémon', 'equipo', 'accion-equipo', () => this.dibujarPanel('pokemon', l)],
        ['Mochila', 'mochila', 'accion-mochila', () => this.dibujarPanel('mochila', l)],
        ['Rendirse', 'bandera', 'accion-rendirse', () => this.confirmarRendicion(l)],
      ];
      const g = crear('div', 'menu');
      for (const [texto, ico, clase, fn] of botones) {
        const b = crear('button', `accion ${clase}`);
        b.append(icono(ico, 'accion-icono'), crear('span', null, texto));
        b.addEventListener('click', () => { sonido.efecto('seleccion'); fn(); });
        g.append(b);
      }
      p.append(g);
      g.querySelector('button').focus();
      return;
    }
    if (modo === 'luchar') return this.panelLuchar(l);
    if (modo === 'pokemon') return this.panelPokemon(l, opciones.forzado);
    if (modo === 'mochila') return this.panelMochila(l);
    if (modo === 'objetivo') return this.panelObjetivo(l, opciones.objeto);
  }

  botonVolver(l) {
    const b = crear('button', 'boton enlace volver', 'Volver');
    b.addEventListener('click', () => this.dibujarPanel('menu', l));
    return b;
  }

  panelLuchar(l) {
    const yo = this.datos(l, this.jugador(l).activo);
    const rival = this.datos(1 - l, this.jugador(1 - l).activo);
    const g = crear('div', 'movimientos');
    const sinPP = yo.movimientos.every((m) => m.pp === 0);
    if (sinPP) {
      const b = crear('button', 'mov', '');
      b.append(crear('strong', null, 'Forcejeo'), crear('span', 'mov-linea', 'Sin PP: golpea y te hiere un poco'));
      b.addEventListener('click', () => this.enviar(l, { tipo: 'atacar', movimiento: 0 }));
      g.append(b);
    }
    yo.movimientos.forEach((m, i) => {
      if (sinPP) return;
      const t = TIPOS[m.tipo] ?? TIPOS.none;
      const b = crear('button', 'mov');
      b.style.setProperty('--tipo', t.color);
      b.style.setProperty('--tipo-texto', t.texto);
      b.disabled = m.pp === 0;
      const mult = efectividad(m.tipo, rival.tipos);
      const pista = textoEfectividad(mult);
      b.append(icono(m.tipo, 'mov-icono'), crear('strong', null, m.nombre));
      const linea = crear('span', 'mov-linea');
      linea.append(crear('span', 'mov-tipo', t.nombre), crear('span', null, `Poder ${m.poder}`),
        crear('span', m.pp <= Math.ceil(m.ppMax / 4) ? 'pp-bajo' : null, `PP ${m.pp}/${m.ppMax}`));
      b.append(linea);
      if (pista) {
        const s = crear('span', `mov-pista ${mult > 1 ? 'buena' : 'mala'}`, pista);
        b.append(s);
      }
      b.setAttribute('aria-label', `${m.nombre}, tipo ${t.nombre}, poder ${m.poder}, ${m.pp} de ${m.ppMax} PP${pista ? ', ' + pista : ''}`);
      b.addEventListener('click', () => this.enviar(l, { tipo: 'atacar', movimiento: i }));
      g.append(b);
    });
    this.panel.append(g, this.botonVolver(l));
    g.querySelector('button:not(:disabled)')?.focus();
  }

  panelPokemon(l, forzado) {
    const j = this.jugador(l);
    if (forzado) this.texto.textContent = `${j.nombre}, ¿quién sale ahora?`;
    const lista = crear('div', 'lista-equipo');
    j.equipo.forEach((pk, i) => {
      const b = crear('button', 'miembro');
      const enCombate = i === j.activo && pk.vida > 0;
      b.disabled = enCombate || pk.vida === 0;
      const img = crear('img'); img.src = this.equipos[l][i].sprites.frente; img.alt = '';
      if (img.src === this.equipos[l][i].sprites.arte) img.classList.add('arte');
      const info = crear('span', 'miembro-info');
      info.append(crear('strong', null, pk.nombre));
      const barra = crear('span', 'mini-vida');
      const relleno = crear('span', 'mini-relleno');
      const f = pk.vida / pk.vidaMax;
      relleno.style.width = `${f * 100}%`;
      relleno.dataset.nivel = f > 0.5 ? 'alta' : f > 0.2 ? 'media' : 'baja';
      barra.append(relleno);
      info.append(barra);
      let nota = `${pk.vida} / ${pk.vidaMax} PS`;
      if (enCombate) nota = 'En combate';
      else if (pk.vida === 0) nota = 'Debilitado';
      else if (ESTADOS[pk.estado]) nota += `, ${ESTADOS[pk.estado].nombre.toLowerCase()}`;
      info.append(crear('span', 'miembro-nota', nota));
      b.append(img, info);
      b.addEventListener('click', () => (forzado ? this.enviarReemplazo(l, i) : this.enviar(l, { tipo: 'cambiar', pokemon: i })));
      lista.append(b);
    });
    this.panel.append(lista);
    if (!forzado) this.panel.append(this.botonVolver(l));
    lista.querySelector('button:not(:disabled)')?.focus();
  }

  panelMochila(l) {
    const j = this.jugador(l);
    const lista = crear('div', 'lista-objetos');
    for (const o of j.mochila) {
      const b = crear('button', 'objeto');
      const alguien = j.equipo.some((pk) => OBJETIVO_OBJETO[o.clave]?.(pk));
      b.disabled = o.cantidad === 0 || !alguien;
      const cabeza = crear('span', 'objeto-cabeza');
      cabeza.append(crear('strong', null, o.nombre), crear('span', 'cantidad', `x${o.cantidad}`));
      b.append(cabeza, crear('span', 'objeto-desc', o.cantidad === 0 ? 'Ya no te quedan.' : alguien ? o.descripcion : 'Ningún Pokémon lo necesita ahora.'));
      b.addEventListener('click', () => this.dibujarPanel('objetivo', l, { objeto: o }));
      lista.append(b);
    }
    this.panel.append(lista, this.botonVolver(l));
    lista.querySelector('button:not(:disabled)')?.focus();
  }

  panelObjetivo(l, objeto) {
    const j = this.jugador(l);
    this.texto.textContent = `¿En quién usarás ${objeto.nombre}?`;
    const lista = crear('div', 'lista-equipo');
    j.equipo.forEach((pk, i) => {
      const b = crear('button', 'miembro');
      b.disabled = !OBJETIVO_OBJETO[objeto.clave]?.(pk);
      const img = crear('img'); img.src = this.equipos[l][i].sprites.frente; img.alt = '';
      const info = crear('span', 'miembro-info');
      info.append(crear('strong', null, pk.nombre),
        crear('span', 'miembro-nota', pk.vida === 0 ? 'Debilitado' : `${pk.vida} / ${pk.vidaMax} PS`));
      b.append(img, info);
      b.addEventListener('click', () => this.enviar(l, { tipo: 'objeto', objeto: objeto.clave, pokemon: i }));
      lista.append(b);
    });
    const volver = crear('button', 'boton enlace volver', 'Volver');
    volver.addEventListener('click', () => this.dibujarPanel('mochila', l));
    this.panel.append(lista, volver);
    lista.querySelector('button:not(:disabled)')?.focus();
  }

  confirmarRendicion(l) {
    this.cortina('¿Rendirte?', 'La batalla termina y gana tu rival.', [
      { texto: 'Seguir luchando', principal: true, accion: () => this.dibujarPanel('menu', l) },
      { texto: 'Sí, rendirme', accion: () => this.enviar(l, { tipo: 'rendirse' }) },
    ]);
  }

  // =================================================================
  // Comunicación con el servidor
  // =================================================================
  async enviar(lado, accion) {
    this.dibujarPanel('espera');
    try {
      const r = await servidor.accion(this.id, { lado, ...accion });
      await this.procesar(r);
    } catch (err) {
      this.mostrarFallo(err);
    }
  }

  async enviarReemplazo(lado, indice) {
    this.dibujarPanel('espera');
    try {
      const r = await servidor.reemplazo(this.id, lado, indice);
      await this.procesar(r);
    } catch (err) {
      this.mostrarFallo(err);
    }
  }

  async procesar(r) {
    this.estado = r.estado;
    if (r.resultado) { this.resultado = r.resultado; this.estadoAventura = r.aventura; }
    await this.reproducir(r.eventos);
    this.sincronizar();
    this.siguientePaso();
  }

  async mostrarFallo(err) {
    this.texto.textContent = err.message;
    this.texto.classList.add('error');
    // Puede que la batalla ya no exista (servidor reiniciado): se vuelve a pedir el estado.
    try {
      const r = await servidor.estado(this.id);
      this.estado = r.estado;
      this.sincronizar();
      const l = [0, 1].find((x) => this.jugador(x).necesitaAccion || this.jugador(x).necesitaReemplazo);
      if (l !== undefined) {
        if (this.jugador(l).necesitaReemplazo) this.dibujarPanel('pokemon', l, { forzado: true });
        else { this.dibujarPanel('menu', l); this.texto.textContent = err.message; this.texto.classList.add('error'); }
      } else this.siguientePaso();
    } catch {
      this.cortina('Se perdió la batalla', `${err.message} Vuelve al inicio para empezar otra.`, [
        { texto: 'Volver al inicio', principal: true, accion: () => this.alTerminar('inicio') },
      ]);
    }
  }

  // =================================================================
  // Cortina (avisos a pantalla completa) y fin
  // =================================================================
  cortina(titulo, texto, botones) {
    const c = $('#cortina');
    $('#cortina-titulo').textContent = titulo;
    $('#cortina-texto').textContent = texto;
    const cont = $('#cortina-botones');
    cont.replaceChildren();
    for (const b of botones) {
      const el = crear('button', `boton ${b.principal ? 'principal' : ''}`, b.texto);
      el.addEventListener('click', () => { c.hidden = true; b.accion(); });
      cont.append(el);
    }
    c.hidden = false;
    cont.querySelector('button').focus();
  }

  mostrarFin() {
    this.dibujarPanel('espera');
    if (this.aventura) {
      const gane = this.estado.ganador === 0;
      const lider = this.jugador(1).nombre;
      this.cortina(gane ? `¡Venciste a ${lider}!` : `${lider} ganó esta vez`,
        gane ? 'Tu equipo se recupera en el Centro Pokémon antes del siguiente reto.'
          : 'Tu equipo se recupera y conserva la experiencia que ganó. Puedes volver a intentarlo.',
        [{ texto: 'Continuar', principal: true, accion: () => this.alTerminar('aventura', { resultado: this.resultado, aventura: this.estadoAventura }) }]);
      return;
    }
    const g = this.estado.ganador;
    const nombres = this.estado.jugadores.map((j) => j.nombre);
    let titulo;
    if (g === 2) titulo = '¡Empate!';
    else if (this.esCPU()) titulo = g === 0 ? '¡Ganaste!' : 'Esta vez ganó el rival';
    else titulo = `¡Ganó ${nombres[g]}!`;
    const enPie = g === 0 || g === 1 ? this.jugador(g).equipo.filter((p) => p.vida > 0).length : 0;
    const turnos = this.estado.turno === 1 ? '1 turno' : `${this.estado.turno} turnos`;
    const texto = g === 2
      ? `Los dos equipos cayeron en el turno ${this.estado.turno}.`
      : `Combate de ${turnos}. ${nombres[g]} terminó con ${enPie} Pokémon en pie.`;
    this.cortina(titulo, texto, [
      { texto: 'Revancha', principal: true, accion: () => this.alTerminar('revancha') },
      { texto: 'Cambiar equipos', accion: () => this.alTerminar('equipos') },
      { texto: 'Volver al inicio', accion: () => this.alTerminar('inicio') },
    ]);
  }
}
