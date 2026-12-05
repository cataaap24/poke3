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
};
