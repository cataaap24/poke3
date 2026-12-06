// Cliente del motor del juego en C++.
//
// Hay dos formas de llegar al mismo código C++ (src/api/Api.cpp):
//   1. Servidor nativo: cuando abres poke3 desde CLion, por HTTP.
//   2. WebAssembly: en GitHub Pages no hay servidor, así que el motor viene
//      compilado a WebAssembly y corre dentro del navegador.
// Las peticiones son idénticas en los dos casos (método, ruta, cuerpo).

let transporte = null;

async function servidorNativo() {
  // El servidor nativo solo existe cuando abres poke3 desde tu computador.
  // En GitHub Pages ni se pregunta (evita un 404 en la consola).
  if (!['localhost', '127.0.0.1', '[::1]'].includes(location.hostname)) return false;
  try {
    const control = new AbortController();
    const reloj = setTimeout(() => control.abort(), 2000);
    const r = await fetch('/api/salud', { signal: control.signal });
    clearTimeout(reloj);
    if (!r.ok) return false;
    const datos = await r.json();
    return datos.juego === 'poke3';
  } catch {
    return false;
  }
}

async function porHttp(metodo, ruta, cuerpo) {
  let r;
  try {
    r = await fetch(ruta, {
      method: metodo,
      headers: cuerpo ? { 'Content-Type': 'application/json' } : undefined,
      body: cuerpo ? JSON.stringify(cuerpo) : undefined,
    });
  } catch {
    throw new Error('El servidor del juego no responde. Revisa que poke3 siga abierto.');
  }
  const datos = await r.json().catch(() => ({}));
  return { estado: r.status, cuerpo: datos };
}

async function motorWasm() {
  let crearMotor;
  try {
    ({ default: crearMotor } = await import(new URL('../motor/poke3.js', import.meta.url)));
  } catch {
    throw new Error('No se encontró el motor del juego. Abre poke3 desde CLion o entra a la versión publicada en GitHub Pages.');
  }
  const modulo = await crearMotor();
  return async (metodo, ruta, cuerpo) => {
    const texto = modulo.ccall('poke3_atender', 'string', ['string', 'string', 'string'],
      [metodo, ruta, cuerpo ? JSON.stringify(cuerpo) : '']);
    return JSON.parse(texto);
  };
}

async function elegirTransporte() {
  if (await servidorNativo()) return { tipo: 'nativo', enviar: porHttp };
  return { tipo: 'webassembly', enviar: await motorWasm() };
}

async function pedir(metodo, ruta, cuerpo) {
  transporte ??= elegirTransporte(); // se decide una sola vez
  const { enviar } = await transporte;
  const { estado, cuerpo: datos } = await enviar(metodo, ruta, cuerpo);
  if (estado >= 400) throw new Error(datos?.error ?? `El motor respondió con el código ${estado}.`);
  return datos;
}

export async function tipoDeMotor() {
  transporte ??= elegirTransporte();
  return (await transporte).tipo;
}

export const servidor = {
  salud: () => pedir('GET', '/api/salud'),
  crearBatalla: (config) => pedir('POST', '/api/batallas', config),
  estado: (id) => pedir('GET', `/api/batallas/${id}`),
  accion: (id, accion) => pedir('POST', `/api/batallas/${id}/accion`, accion),
  reemplazo: (id, lado, pokemon) => pedir('POST', `/api/batallas/${id}/reemplazo`, { lado, pokemon }),
  historial: () => pedir('GET', '/api/historial'),
  aventura: {
    obtener: (jugador) => pedir('GET', `/api/aventura?jugador=${encodeURIComponent(jugador)}`),
    crear: (jugador, equipo) => pedir('POST', '/api/aventura', { jugador, equipo }),
    combate: (jugador, rival) => pedir('POST', '/api/aventura/combate', { jugador, rival }),
    evolucionar: (jugador, indice, pokemon) => pedir('POST', '/api/aventura/evolucionar', { jugador, indice, pokemon }),
    movimientos: (jugador, indice, movimientos) => pedir('POST', '/api/aventura/movimientos', { jugador, indice, movimientos }),
    recompensa: (jugador, pokemon) => pedir('POST', '/api/aventura/recompensa', { jugador, pokemon }),
    primero: (jugador, indice) => pedir('POST', '/api/aventura/primero', { jugador, indice }),
    abandonar: (jugador) => pedir('POST', '/api/aventura/abandonar', { jugador }),
  },
};
