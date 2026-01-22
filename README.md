## Personal Accounting System

### Requirements
- Python >= 3.12
- Poetry
---
### Build (C++)

**Option A: VSCode (recommended)**
- Install the **CMake Tools** extension
- Run **CMake: Build** (or click the Build button in the status bar)
- The executable will be generated under `./build/`

**Option B: Command line**
```bash
cmake -S . -B build
cmake --build build
```
---

### Quick Start

1. Build the C++ executable 
   see **Build (C++)** above

2. Create the environment config file:

   **macOS / Linux**
   ```bash
   cp .env.example .env
   ```

   **Windows**
   ```powershell
   Copy-Item .env.example .env
   ```

3. Install dependencies:

   **Windows/macOS/Linux**
   ```
   poetry install
   ```

4. Run the app
   ```
   poetry run streamlit run ./frontend/app.py
   ```