Lee AGENTS.md y sigue sus reglas. Trabaja solo en esta tarea, cambios chicos y verificables.

Con script de Python del editor de Unreal (Tools/create_item_assets.py), crea los .uasset que los .cpp referencien y que aun no existan: DataAssets o Blueprints hijos de las clases C++ de items, con placeholder y datos por tier.
- Antes de crear, investiga referencias y dependencias para no duplicar.
- Compila cada Blueprint creado; si no compila, revierte ese asset y reporta.
- Pines: todo pin necesario conectado; desconectado solo si la logica lo pide, justificado por escrito.
- Si la API no permite conectar algo, deja lista exacta de conexiones manuales para Isaac.
Deja el script guardado en Tools/ para poder re-ejecutarlo.
