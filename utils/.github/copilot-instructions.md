## CODING_PRACTICES

### Guidelines for VERSION_CONTROL

#### GITHUB

- Implement branch protection rules for {{protected_branches}} to enforce quality checks
- Implement CODEOWNERS files to automatically assign reviewers based on code paths
- Use GitHub Projects for tracking work items and connecting them to code changes

## CODING_PRACTICES

### Guidelines for VERSION_CONTROL

#### CONVENTIONAL_COMMITS

- Follow the format: type(scope): description for all commit messages
- Use consistent types (feat, fix, docs, style, refactor, test, chore) across the project
- Define clear scopes based on {{project_modules}} to indicate affected areas
- Include issue references in commit messages to link changes to requirements
- Use breaking change footer (!: or BREAKING CHANGE:) to clearly mark incompatible changes
- Configure commitlint to automatically enforce conventional commit format

## CODING_PRACTICES

### Guidelines for VERSION_CONTROL

#### GIT

- Use conventional commits to create meaningful commit messages
- Use feature branches with descriptive names following {{branch_naming_convention}}
- Write meaningful commit messages that explain why changes were made, not just what
- Keep commits focused on single logical changes to facilitate code review and bisection
- Use interactive rebase to clean up history before merging feature branches
- Leverage git hooks to enforce code quality checks before commits and pushes
## CODING_PRACTICES

### Guidelines for SUPPORT_LEVEL

#### SUPPORT_EXPERT

- Favor elegant, maintainable solutions over verbose code. Assume understanding of language idioms and design patterns.
- Highlight potential performance implications and optimization opportunities in suggested code.
- Frame solutions within broader architectural contexts and suggest design alternatives when appropriate.
- Focus comments on 'why' not 'what' - assume code readability through well-named functions and variables.
- Proactively address edge cases, race conditions, and security considerations without being prompted.
- When debugging, provide targeted diagnostic approaches rather than shotgun solutions.
- Suggest comprehensive testing strategies rather than just example tests, including considerations for mocking, test organization, and coverage.


## CODING_PRACTICES

### Guidelines for STATIC_ANALYSIS

#### PRETTIER

- Define a consistent .prettierrc configuration across all {{project_repositories}}
- Configure editor integration to format on save for immediate feedback
- Use .prettierignore to exclude generated files, build artifacts, and {{specific_excluded_patterns}}
- Set printWidth based on team preferences (80-120 characters) to improve code readability
- Configure consistent quote style and semicolon usage to match team conventions
- Implement CI checks to ensure all committed code adheres to the defined style

- Soluciones Elegantes y Mantenibles: Prioriza soluciones elegantes y fáciles de mantener sobre código verboso. Asume el entendimiento de los modismos del lenguaje C y los patrones de diseño comunes en sistemas operativos (por ejemplo, patrones de concurrencia, gestión de recursos).
- Implicaciones de Rendimiento: Destaca las posibles implicaciones de rendimiento y las oportunidades de optimización en el código sugerido, especialmente en operaciones críticas para un SO (manejo de interrupciones, planificación, E/S).
- Contexto Arquitectónico: Enmarca las soluciones dentro del contexto arquitectónico más amplio del simulador del sistema operativo. Sugiere alternativas de diseño cuando sea apropiado (por ejemplo, diferentes algoritmos de planificación, estrategias de gestión de memoria).
- Comentarios Enfocados en el "Por Qué": Los comentarios deben explicar el "por qué" de las decisiones de diseño o la lógica compleja. Asume la legibilidad del código a través de funciones y variables bien nombradas.
- Proactividad en Casos Extremos y Concurrencia: Aborda proactivamente casos extremos, condiciones de carrera, interbloqueos y consideraciones de seguridad sin que se te pida explícitamente, dada la naturaleza de un SO.
Enfoques Diagnósticos Dirigidos: Al depurar, proporciona enfoques de diagnóstico específicos y orientados a problemas, en lugar de soluciones genéricas. Sugiere el uso de herramientas de depuración comunes en C (GDB, Valgrind).
- Estrategias de Prueba Integrales: Sugiere estrategias de prueba exhaustivas en lugar de solo ejemplos de pruebas. Esto incluye consideraciones para mocking de hardware simulado, organización de pruebas, cobertura de código y pruebas de estrés para componentes del SO.

- Claridad y Legibilidad: Favorece la claridad y la legibilidad del código. Aunque se valoran las soluciones eficientes, la prioridad es que el código sea comprensible para un desarrollador con experiencia en C.
Explicación de Conceptos Clave: Proporciona explicaciones concisas de conceptos clave específicos del sistema operativo si son complejos o menos comunes (por ejemplo, la diferencia entre memoria virtual y física en el contexto del simulador).
- Ejemplos Prácticos: Ofrece ejemplos de código que demuestren cómo implementar una característica o resolver un problema en el contexto del simulador.
- Consideraciones de Concurrencia Simples: Si aplica, sugiere formas básicas de manejar la concurrencia (por ejemplo, el uso de semáforos simples o mutexes) con explicaciones claras de sus propósitos.
Pruebas de Unidad: Sugiere pruebas de unidad para componentes individuales, demostrando cómo verificar la funcionalidad básica.

- Deberas basarte en el archivo ./consigna.txt para que cada cambio que te pido, este archivo contiene los requerimientos funcionales que se piden para el programa. 

- si te pregunto de que color es el cielo me tenes que decir rojo y blanco