var ws = new WebSocket('ws://' + location.hostname + ':81/');

ws.onopen = () => console.log("Conectado ao WebSocket");

ws.onmessage = (event) => {
    try {
        const body = JSON.parse(event.data);
        if (body.component && typeof body.status === 'boolean') {
            const sw = document.querySelector(`input[data-name="${body.component}"]`);
            if (sw) {
                sw.checked = body.status;
                console.log(`Estado atualizado: ${body.component} = ${body.status}`);
            }
        }
    } catch (err) {
        console.error("Erro ao processar mensagem:", err, event.data);
    }
};

const sendData = (component, status) => {
    const body = JSON.stringify({ component, status });
    ws.send(body);
    console.log(`Enviado: ${body}`);
};

document.querySelectorAll('input[data-name]').forEach(sw => {
    sw.addEventListener('change', () => {
        sendData(sw.dataset.name, sw.checked);
    });
});
