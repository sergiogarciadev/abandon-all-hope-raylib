const vscode = require('vscode');
const crypto = require('crypto');

/** @type {vscode.WebviewPanel | undefined} */
let currentPanel;

function activate(context) {
  const disposable = vscode.commands.registerCommand('abandonAllHope.play', () => {
    if (currentPanel) {
      currentPanel.reveal(vscode.ViewColumn.One);
      return;
    }

    const mediaRoot = vscode.Uri.joinPath(context.extensionUri, 'media');
    const panel = vscode.window.createWebviewPanel(
      'abandonAllHope',
      'Abandon All Hope',
      vscode.ViewColumn.One,
      {
        enableScripts: true,
        retainContextWhenHidden: true,
        localResourceRoots: [mediaRoot]
      }
    );

    currentPanel = panel;
    panel.onDidDispose(() => {
      currentPanel = undefined;
    }, null, context.subscriptions);

    panel.webview.html = getWebviewHtml(panel.webview, mediaRoot);
  });

  context.subscriptions.push(disposable);
}

function deactivate() {}

function getWebviewHtml(webview, mediaRoot) {
  const nonce = crypto.randomBytes(16).toString('base64');
  const scriptUri = webview.asWebviewUri(vscode.Uri.joinPath(mediaRoot, 'abandon_all_hope.js'));
  const wasmUri = webview.asWebviewUri(vscode.Uri.joinPath(mediaRoot, 'abandon_all_hope.wasm'));
  const dataUri = webview.asWebviewUri(vscode.Uri.joinPath(mediaRoot, 'abandon_all_hope.data'));

  const csp = [
    "default-src 'none'",
    `script-src ${webview.cspSource} 'wasm-unsafe-eval' 'nonce-${nonce}'`,
    `style-src ${webview.cspSource} 'unsafe-inline'`,
    `connect-src ${webview.cspSource} data: blob:`,
    `img-src ${webview.cspSource} data: blob:`,
    `media-src ${webview.cspSource} data: blob:`
  ].join('; ');

  return `<!doctype html>
<html lang="en">
  <head>
    <meta charset="utf-8" />
    <meta http-equiv="Content-Security-Policy" content="${csp}" />
    <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no" />
    <title>Abandon All Hope</title>
    <style>
      html, body {
        margin: 0;
        padding: 0;
        width: 100%;
        height: 100%;
        overflow: hidden;
        background: #05060a;
        color: #d8dce6;
        font-family: system-ui, -apple-system, sans-serif;
      }
      #canvas {
        display: block;
        width: 100%;
        height: 100%;
        border: 0 none;
        outline: none;
        background: #05060a;
      }
      #status {
        position: fixed;
        inset: 0;
        display: flex;
        align-items: center;
        justify-content: center;
        background: #05060a;
        font-size: 14px;
        letter-spacing: 0.04em;
        pointer-events: none;
        transition: opacity 0.2s ease;
      }
      #status.hidden {
        opacity: 0;
      }
    </style>
  </head>
  <body>
    <canvas class="emscripten" id="canvas" tabindex="0" oncontextmenu="event.preventDefault()"></canvas>
    <div id="status">Loading Abandon All Hope...</div>
    <script nonce="${nonce}">
      (function () {
        var canvas = document.getElementById('canvas');
        var statusEl = document.getElementById('status');

        function focusCanvas() {
          if (canvas) canvas.focus();
        }
        canvas.addEventListener('pointerdown', focusCanvas);
        window.addEventListener('load', focusCanvas);

        var assetMap = {
          'abandon_all_hope.wasm': ${JSON.stringify(wasmUri.toString())},
          'abandon_all_hope.data': ${JSON.stringify(dataUri.toString())}
        };

        window.Module = {
          canvas: canvas,
          locateFile: function (path, prefix) {
            return assetMap[path] || (prefix + path);
          },
          onRuntimeInitialized: function () {
            if (statusEl) statusEl.classList.add('hidden');
            focusCanvas();
          },
          print: function (text) {
            if (arguments.length > 1) text = Array.prototype.slice.call(arguments).join(' ');
            console.log(text);
          },
          printErr: function (text) {
            if (arguments.length > 1) text = Array.prototype.slice.call(arguments).join(' ');
            console.error(text);
          }
        };
      })();
    </script>
    <script nonce="${nonce}" async src="${scriptUri}"></script>
  </body>
</html>`;
}

module.exports = {
  activate,
  deactivate
};
