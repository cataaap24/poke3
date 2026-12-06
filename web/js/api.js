// Cliente del servidor local en C++ (src/servidor/Servidor.cpp).

async function pedir(metodo, ruta, cuerpo) {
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
  if (!r.ok) throw new Error(datos.error ?? `El servidor respondió con el código ${r.status}.`);
  return datos;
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
