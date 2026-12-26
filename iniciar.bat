@echo off
REM Inicia o registro de pedidos (janela separada) e o painel web.
start "Coletor - Comunicador Assistivo" cmd /k python painel\coletar.py
timeout /t 3 /nobreak >nul
python -m streamlit run painel\app.py
