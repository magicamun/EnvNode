// EnvNode: see repository LICENSE.
const form = document.querySelector('#import');
if (form) {
    form.addEventListener('submit', async event => {
        event.preventDefault();
        const button = form.querySelector('button');
        const status = document.querySelector('#import-status');
        const files = Array.from(document.querySelector('#reports').files);
        button.disabled = true;
        status.replaceChildren();
        try {
            for (const file of files) {
                const item = document.createElement('li');
                item.textContent = file.name + ' · Import läuft';
                status.append(item);
                try {
                    const response = await fetch(form.action, {
                        method: 'POST', headers: {'Content-Type': 'application/json'}, body: file,
                    });
                    const result = await response.json();
                    if (!response.ok) throw new Error(result.message);
                    item.textContent = file.name + ' · ';
                    const link = document.createElement('a');
                    link.href = result.url;
                    link.textContent = result.message;
                    item.append(link);
                } catch (error) {
                    item.className = 'error';
                    item.textContent = file.name + ' · ' + error.message;
                }
            }
        } finally {
            button.disabled = false;
        }
    });
}

const deleteButton = document.querySelector('#delete-run');
if (deleteButton) {
    deleteButton.addEventListener('click', async () => {
        deleteButton.disabled = true;
        const status = document.querySelector('#delete-status');
        status.textContent = '';
        try {
            const response = await fetch(deleteButton.dataset.url, {
                method: 'POST',
                headers: {'Content-Type': 'application/json'},
                body: JSON.stringify({confirm: true}),
            });
            if (!response.redirected || !response.ok) {
                throw new Error('Das Löschen konnte nicht bestätigt werden. Bitte lade die Seite neu.');
            }
            window.location.assign(response.url);
        } catch (error) {
            status.textContent = error.message;
            deleteButton.disabled = false;
        }
    });
}
