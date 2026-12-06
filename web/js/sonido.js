// Sonido del juego.
//
// Los gritos son los reales de cada Pokémon (archivos .ogg de la PokeAPI).
// Los efectos (golpes, curación, subir de nivel...) se sintetizan aquí con
// Web Audio: no hay archivos de audio en el proyecto y ninguna melodía es
// de los juegos originales.

const CLAVE = 'poke3:silencio';
let contexto = null;
let silencio = false;
try { silencio = localStorage.getItem(CLAVE) === '1'; } catch { /* sin almacenamiento */ }

const escuchas = new Set();

function ctx() {
  if (!contexto) {
    const Clase = window.AudioContext || window.webkitAudioContext;
    if (!Clase) return null;
    contexto = new Clase();
  }
  // Los navegadores arrancan el audio "suspendido" hasta que el usuario toca algo.
  if (contexto.state === 'suspended') contexto.resume().catch(() => {});
  return contexto;
}

// Una nota: frecuencia, inicio y duración en segundos.
function nota(frecuencia, inicio, duracion, { forma = 'square', volumen = 0.06, hasta = null } = {}) {
  const c = ctx();
  if (!c) return;
  const t = c.currentTime + inicio;
  const osc = c.createOscillator();
  const gan = c.createGain();
  osc.type = forma;
  osc.frequency.setValueAtTime(frecuencia, t);
  if (hasta) osc.frequency.exponentialRampToValueAtTime(hasta, t + duracion);
  gan.gain.setValueAtTime(volumen, t);
  gan.gain.exponentialRampToValueAtTime(0.0001, t + duracion);
  osc.connect(gan).connect(c.destination);
  osc.start(t);
  osc.stop(t + duracion + 0.02);
}

function ruido(inicio, duracion, volumen = 0.12) {
  const c = ctx();
  if (!c) return;
  const t = c.currentTime + inicio;
  const muestras = Math.floor(c.sampleRate * duracion);
  const buffer = c.createBuffer(1, muestras, c.sampleRate);
  const datos = buffer.getChannelData(0);
  for (let i = 0; i < muestras; i++) datos[i] = (Math.random() * 2 - 1) * (1 - i / muestras);
  const fuente = c.createBufferSource();
  const gan = c.createGain();
  const filtro = c.createBiquadFilter();
  filtro.type = 'lowpass';
  filtro.frequency.value = 1800;
  fuente.buffer = buffer;
  gan.gain.value = volumen;
  fuente.connect(filtro).connect(gan).connect(c.destination);
  fuente.start(t);
}

const EFECTOS = {
  seleccion: () => nota(880, 0, 0.06, { volumen: 0.04 }),
  ataque: () => nota(300, 0, 0.18, { forma: 'sawtooth', volumen: 0.04, hasta: 900 }),
  golpe: () => { ruido(0, 0.16); nota(160, 0, 0.12, { forma: 'triangle', volumen: 0.1, hasta: 70 }); },
  superEficaz: () => { ruido(0, 0.25, 0.18); nota(220, 0, 0.2, { forma: 'square', volumen: 0.06, hasta: 60 }); nota(660, 0.08, 0.1, { volumen: 0.04 }); },
  pocoEficaz: () => { ruido(0, 0.1, 0.06); nota(140, 0, 0.1, { forma: 'triangle', volumen: 0.06 }); },
  fallo: () => nota(500, 0, 0.25, { forma: 'sine', volumen: 0.05, hasta: 200 }),
  debilitado: () => nota(520, 0, 0.7, { forma: 'square', volumen: 0.05, hasta: 70 }),
  curar: () => [523, 659, 784, 1047].forEach((f, i) => nota(f, i * 0.07, 0.18, { forma: 'sine', volumen: 0.06 })),
  estado: () => [400, 300, 400, 300].forEach((f, i) => nota(f, i * 0.06, 0.06, { volumen: 0.04 })),
  experiencia: () => nota(440, 0, 0.5, { forma: 'sine', volumen: 0.035, hasta: 1320 }),
  nivel: () => [523, 659, 784, 1047, 784, 1047].forEach((f, i) => nota(f, i * 0.09, 0.14, { volumen: 0.05 })),
  evolucion: () => [392, 494, 587, 784, 988, 1175, 1568].forEach((f, i) => nota(f, i * 0.12, 0.3, { forma: 'triangle', volumen: 0.07 })),
  victoria: () => [523, 523, 523, 659, 784, 659, 784, 1047].forEach((f, i) =>
    nota(f, [0, 0.12, 0.24, 0.36, 0.6, 0.84, 0.96, 1.2][i], i === 7 ? 0.6 : 0.16, { volumen: 0.06 })),
  derrota: () => [392, 370, 349, 330].forEach((f, i) => nota(f, i * 0.28, 0.32, { forma: 'triangle', volumen: 0.07 })),
  brillo: () => [1568, 2093, 2637].forEach((f, i) => nota(f, i * 0.06, 0.12, { forma: 'sine', volumen: 0.04 })),
};

export const sonido = {
  get silenciado() { return silencio; },

  alternar() {
    silencio = !silencio;
    try { localStorage.setItem(CLAVE, silencio ? '1' : '0'); } catch { /* nada */ }
    escuchas.forEach((fn) => fn(silencio));
    if (!silencio) EFECTOS.seleccion();
    return silencio;
  },

  alCambiar(fn) { escuchas.add(fn); fn(silencio); },

  efecto(nombre) {
    if (silencio || !EFECTOS[nombre]) return;
    try { EFECTOS[nombre](); } catch { /* el audio nunca debe romper el juego */ }
  },

  // Reproduce el grito real. 'velocidad' < 1 lo hace más grave (al debilitarse).
  grito(url, velocidad = 1) {
    if (silencio || !url) return;
    try {
      const audio = new Audio(url);
      audio.volume = 0.35;
      audio.playbackRate = velocidad;
      audio.preservesPitch = false;
      audio.play().catch(() => {});
    } catch { /* formato no soportado: se omite */ }
  },
};

// Botón de silencio reutilizable.
export function botonSonido() {
  const b = document.createElement('button');
  b.type = 'button';
  b.className = 'boton enlace sonido';
  sonido.alCambiar((s) => {
    b.textContent = s ? 'Sonido apagado' : 'Sonido encendido';
    b.setAttribute('aria-pressed', String(!s));
  });
  b.addEventListener('click', () => sonido.alternar());
  return b;
}
