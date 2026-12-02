# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ



**CI/CD** (Continuous Integration / Continuous Delivery або Continuous Deployment) — це набір практик DevOps, спрямованих на автоматизацію інтеграції коду, збірки, тестування, пакування та розгортання програмного забезпечення.



- **Безперервна інтеграція (CI)** передбачає автоматичний запуск перевірок (компіляція, статичний аналіз, модульні тести) при кожному коміті чи створенні Merge Request. Це дозволяє виявляти регресії та помилки інтеграції на ранніх етапах.

- **Безперервна доставка / розгортання (CD)** автоматизує підготовку артефактів, складання Docker-образів та викладання застосунку у тестове (`staging`) або робоче (`production`) середовище.



У **GitLab CI/CD** конвеєр (pipeline) описується декларативно у файлі `.gitlab-ci.yml` у корені репозиторію. Pipeline складається зі **стадій (`stages`)**, які виконуються послідовно, та **завдань (`jobs`)** усередині кожної стадії, що можуть виконуватися паралельно.



Для виконання завдань використовується агент **GitLab Runner**. Найпоширенішим ізольованим виконавцем є **Docker executor**, який запускає кожне завдання у свіжому Docker-контейнері на основі вказаного базового образу (`image`). Для збірки Docker-образів усередині CI-завдання застосовується сервіс **Docker-in-Docker (`docker:dind`)**.



Для прискорення повторних запусків використовується **кешування (`cache`)** (наприклад, каталогу `node_modules/`), а для передачі результатів роботи між стадіями або їх збереження після завершення конвеєра — **артефакти (`artifacts`)**. Чутливі дані (токени реєстрації, паролі реєстрів контейнерів) ніколи не зберігаються у репозиторії, а передаються через **захищені змінні середовища (Protected CI/CD Variables)**.



# 2. СТРУКТУРА CI/CD-ПРОЄКТУ



Проєкт лабораторної роботи №7 моделює типовий TypeScript/Node.js-сервіс із повним циклом валідації, контейнеризації та автоматизації CI/CD у GitLab:



- `.gitlab-ci.yml` — декларативний опис 5-стадійного CI/CD pipeline (`validate`, `build`, `test`, `package`, `deploy`).

- `Dockerfile` — багатоетапна (multi-stage) інструкція збірки легковагого production-контейнера на базі `node:20-alpine`.

- `docker-compose.runner.yml` — конфігурація сервісу `gitlab-runner` з Docker executor через проброс сокета `/var/run/docker.sock`.

- `package.json` — маніфест Node.js-проєкту зі скриптами `build`, `validate`, `test` та залежностями розробки (`typescript`, `@types/node`).

- `tsconfig.json` — конфігурація компілятора TypeScript зі строгим режимом (`strict: true`).

- `src/validate-config.ts` — утиліта перевірки коректності `.gitlab-ci.yml` (наявність обов'язкових стадій і завдань).

- `scripts/register-runner.ps1` — PowerShell-шаблон команд встановлення та реєстрації GitLab Runner із безпечним заповнювачем токена.



# 3. ДЕТАЛЬНИЙ РОЗБІР КЛЮЧОВИХ МЕХАНІЗМІВ ТА КОНФІГУРАЦІЙ



## 3.1. Структура `.gitlab-ci.yml`



Файл `.gitlab-ci.yml` визначає поведінку GitLab CI/CD за допомогою таких ключових директив:



| Директива | Призначення та особливості в проєкті |

|---|---|

| `stages` | Задає порядок виконання етапів: `validate` -> `build` -> `test` -> `package` -> `deploy`. |

| `variables` | Глобальні змінні конвеєра: `NODE_VERSION: "20"`, `IMAGE_NAME: "$CI_REGISTRY_IMAGE/lab7"`, `IMAGE_TAG: "$CI_COMMIT_SHORT_SHA"`. |

| `cache` | Кешує `node_modules/` із ключем `"$CI_COMMIT_REF_SLUG"` (окремий кеш для кожної гілки), прискорюючи `npm ci`. |

| `image` | Базовий Docker-образ для конкретного завдання: `node:$NODE_VERSION`, `docker:24.0.5`, `alpine:3.19`. |

| `services` | Додаткові контейнери-сервіси, що запускаються поруч із завданням. У `build:docker` використовується `docker:24.0.5-dind` із `DOCKER_TLS_CERTDIR: "/certs"`. |

| `script` | Послідовність shell-команд, які виконує Runner усередині контейнера (будь-який ненульовий код виходу зупиняє завдання). |

| `rules` | Умови запуску завдання: `validate:typescript` виконується для гілок `main`, `develop` і `merge_request_event`; `build:docker` — лише для `main`; `deploy:staging` — лише для `main` з ручним підтвердженням (`when: manual`). |

| `artifacts` | Зберігає вихідні файли завдань у GitLab: `coverage/` (термін зберігання `1 week`) у `test:unit` та `*.tar.gz` (`30 days`) у `package:tarball`. |

| `environment` | Прив'язує завдання `deploy:staging` до середовища `staging` з URL `https://staging.example.com`. |



## 3.2. Багатоетапний `Dockerfile`



`Dockerfile` реалізує патерн **multi-stage build**, що зменшує фінальний розмір образу та підвищує безпеку:

1. **Етап `builder`** (`FROM node:20-alpine AS builder`): встановлює всі залежності (`npm ci`), включно з `typescript` та `@types/node`, копіює `tsconfig.json` та `src/`, компілює TypeScript у JavaScript (`npm run build` -> `dist/`).

2. **Етап `runtime`** (`FROM node:20-alpine AS runtime`): встановлює `NODE_ENV=production`, інсталює лише production-залежності (`npm ci --omit=dev`), копіює з першого етапу лише скомпільовану папку `dist/` (`COPY --from=builder`), перемикає користувача на непривілейованого `USER node`, відкриває порт `3000` (`EXPOSE 3000`) та задає команду запуску `CMD ["node", "dist/validate-config.js"]`.



## 3.3. Конфігурація `GitLab Runner` (Docker executor)



Розгортання раннера описане у `docker-compose.runner.yml` та `scripts/register-runner.ps1`:

- Образ `gitlab/gitlab-runner:latest` із політикою перезапуску `restart: always`.

- Том `/var/run/docker.sock:/var/run/docker.sock` надає контейнеру раннера доступ до демона Docker хоста для створення ізольованих контейнерів під кожне CI-завдання.

- Іменований том `runner-config:/etc/gitlab-runner` зберігає файл конфігурації `config.toml` між перезапусками.

- Змінна середовища `REGISTRATION_TOKEN=${RUNNER_REGISTRATION_TOKEN}` передається зовні без жорсткого кодування секретів.

- У `scripts/register-runner.ps1` наведено безпечний шаблон команди `gitlab-runner register` з `--executor "docker"`, базовим образом `--docker-image "node:20-alpine"` та заповнювачем `"<RUNNER_REGISTRATION_TOKEN>"`.



## 3.4. Скрипт валідації `src/validate-config.ts`



Скрипт написаний на TypeScript з використанням лише вбудованих модулів Node.js (`fs`, `path`) без сторонніх YAML-парсерів:

- Константи `REQUIRED_STAGES = ["validate", "build", "test", "package", "deploy"]` та `REQUIRED_JOBS = ["validate:typescript", "build:docker"]` визначають мінімальний контракт конфігурації.

- Функція `main()`:

  1. Зчитує файл `.gitlab-ci.yml` із поточного робочого каталогу (`process.cwd()`).

  2. Знаходить рядок `stages:` і зчитує всі елементи списку `- <stage>` до наступного блоку верхнього рівня (`/^\S/`).

  3. Порівнює знайдені стадії з `REQUIRED_STAGES` і перевіряє наявність кожного завдання з `REQUIRED_JOBS` за допомогою регулярного виразу `^<job>:` з прапорцем `m`.

  4. Виводить звіт (`Stages found`, `Missing stages`, `Missing jobs`). Якщо є пропущені елементи, виводить `RESULT: FAIL` і завершує процес з кодом `1` (`process.exit(1)`), інакше виводить `RESULT: PASS` і завершується з кодом `0`.



# 4. ПОВНІ ТЕКСТИ КОНФІГУРАЦІЙ ТА ПРОГРАМ



Нижче наведено точні тексти файлів з поточного каталогу проєкту.



## Файл `.gitlab-ci.yml`



```yml

# File: .gitlab-ci.yml
# Purpose: Validate, build, package, and manually deploy the Lab 7 sample.
# Author: Цимбалюк Р. І.
# End of file: .gitlab-ci.yml

stages:
  - validate
  - test
  - build
  - package
  - deploy

variables:
  NODE_VERSION: "20"
  IMAGE_NAME: "$CI_REGISTRY_IMAGE/lab7"
  IMAGE_TAG: "$CI_COMMIT_SHORT_SHA"
  DOCKER_HOST: "tcp://docker:2376"
  DOCKER_TLS_CERTDIR: "/certs"
  DOCKER_TLS_VERIFY: "1"
  DOCKER_CERT_PATH: "$DOCKER_TLS_CERTDIR/client"

cache:
  key: "$CI_COMMIT_REF_SLUG"
  paths:
    - node_modules/

validate:typescript:
  stage: validate
  image: node:$NODE_VERSION
  script:
    - npm ci
    - npm run build
  rules:
    - if: '$CI_COMMIT_BRANCH == "main" || $CI_COMMIT_BRANCH == "develop"'
    - if: '$CI_PIPELINE_SOURCE == "merge_request_event"'

test:config:
  stage: test
  image: node:$NODE_VERSION
  script:
    - npm ci
    - npm run build
    - npm test
  rules:
    - if: '$CI_COMMIT_BRANCH == "main" || $CI_COMMIT_BRANCH == "develop"'
    - if: '$CI_PIPELINE_SOURCE == "merge_request_event"'

build:docker:
  stage: build
  image: docker:24.0.5
  services:
    - name: docker:24.0.5-dind
      alias: docker
  script:
    - echo "$CI_REGISTRY_PASSWORD" | docker login "$CI_REGISTRY" --username "$CI_REGISTRY_USER" --password-stdin
    - docker build --pull -t "$IMAGE_NAME:$IMAGE_TAG" .
    - docker push "$IMAGE_NAME:$IMAGE_TAG"
  rules:
    - if: '$CI_COMMIT_BRANCH == "main"'

package:tarball:
  stage: package
  image: alpine:3.19
  script:
    - tar -czf "lab7-$CI_COMMIT_SHORT_SHA.tar.gz" src Dockerfile .gitlab-ci.yml package.json package-lock.json tsconfig.json
  artifacts:
    paths:
      - "*.tar.gz"
    expire_in: 30 days

deploy:staging:
  stage: deploy
  image: alpine:3.19
  script:
    - echo "Deployment placeholder: connect the staging host and replace this command."
  rules:
    - if: '$CI_COMMIT_BRANCH == "main"'
      when: manual
  environment:
    name: staging
    url: "https://staging.example.com"

```



## Файл `Dockerfile`



```dockerfile

# File: Dockerfile
# Purpose: Multi-stage Node/TypeScript build for Lab 7
# Author: Цимбалюк Р. І.
# End of file: Dockerfile

FROM node:20-alpine AS builder
WORKDIR /app
COPY package*.json ./
RUN npm ci
COPY tsconfig.json ./
COPY src ./src
RUN npm run build

FROM node:20-alpine AS runtime
WORKDIR /app
ENV NODE_ENV=production
COPY --from=builder /app/package*.json ./
RUN npm ci --omit=dev
COPY --from=builder /app/dist ./dist
USER node
EXPOSE 3000
CMD ["node", "dist/validate-config.js"]

```



## Файл `docker-compose.runner.yml`



```yml

# File: docker-compose.runner.yml
# Purpose: Registers and runs a Docker-executor GitLab Runner.
# Author: Цимбалюк Р. І.
# End of file: docker-compose.runner.yml

services:
  gitlab-runner:
    image: gitlab/gitlab-runner:alpine
    restart: unless-stopped
    environment:
      CI_SERVER_URL: ${CI_SERVER_URL:?Set CI_SERVER_URL}
      RUNNER_AUTH_TOKEN: ${RUNNER_AUTH_TOKEN:?Set RUNNER_AUTH_TOKEN}
    volumes:
      - /var/run/docker.sock:/var/run/docker.sock
      - runner-config:/etc/gitlab-runner
    entrypoint: ["/bin/sh", "-c"]
    command:
      - >-
        if [ ! -s /etc/gitlab-runner/config.toml ]; then
          gitlab-runner register --non-interactive --url "$CI_SERVER_URL"
          --token "$RUNNER_AUTH_TOKEN" --executor docker
          --docker-image "node:20-alpine" --docker-privileged;
        fi;
        exec gitlab-runner run --user=gitlab-runner --working-directory=/home/gitlab-runner

volumes:
  runner-config:

```



## Файл `package.json`



```json

{
  "name": "lab7-cicd",
  "version": "1.0.0",
  "description": "Lab 7 CI/CD validation project",
  "scripts": {
    "build": "tsc",
    "validate": "node dist/validate-config.js",
    "test": "node dist/validate-config.js"
  },
  "devDependencies": {
    "typescript": "^5.3.0",
    "@types/node": "^20.0.0"
  }
}

```



## Файл `package-lock.json`



```json

{
  "name": "lab7-cicd",
  "version": "1.0.0",
  "lockfileVersion": 3,
  "requires": true,
  "packages": {
    "": {
      "name": "lab7-cicd",
      "version": "1.0.0",
      "devDependencies": {
        "@types/node": "^20.0.0",
        "typescript": "^5.3.0"
      }
    },
    "node_modules/@types/node": {
      "version": "20.19.43",
      "resolved": "https://registry.npmjs.org/@types/node/-/node-20.19.43.tgz",
      "integrity": "sha512-6oYBAi5ikg4Pl+kGsoYtawUMBT2zZMCvPNF7pVLnHZfd1zf38DRiWn/gT01RYCdUqkv7Fhr+C9ot4/tb+2sVvA==",
      "dev": true,
      "license": "MIT",
      "dependencies": {
        "undici-types": "~6.21.0"
      }
    },
    "node_modules/typescript": {
      "version": "5.9.3",
      "resolved": "https://registry.npmjs.org/typescript/-/typescript-5.9.3.tgz",
      "integrity": "sha512-jl1vZzPDinLr9eUt3J/t7V6FgNEw9QjvBPdysz9KfQDD41fQrC2Y4vKQdiaUpFT4bXlb1RHhLpp8wtm6M5TgSw==",
      "dev": true,
      "license": "Apache-2.0",
      "bin": {
        "tsc": "bin/tsc",
        "tsserver": "bin/tsserver"
      },
      "engines": {
        "node": ">=14.17"
      }
    },
    "node_modules/undici-types": {
      "version": "6.21.0",
      "resolved": "https://registry.npmjs.org/undici-types/-/undici-types-6.21.0.tgz",
      "integrity": "sha512-iwDZqg0QAGrg9Rav5H4n0M64c3mkR59cJ6wQp+7C4nI0gsmExaedaYLNO44eT4AtBBwjbTiGPMlt2Md0T9H9JQ==",
      "dev": true,
      "license": "MIT"
    }
  }
}

```



## Файл `tsconfig.json`



```json

{
  "compilerOptions": {
    "target": "ES2020",
    "module": "CommonJS",
    "outDir": "dist",
    "rootDir": "src",
    "strict": true,
    "esModuleInterop": true,
    "skipLibCheck": true
  },
  "include": ["src"]
}

```



## Файл `src/validate-config.ts`



```ts

// File: src/validate-config.ts
// Validates the required stages and jobs in this project's GitLab pipeline.
// Author: Цимбалюк Р. І.

import * as fs from "fs";
import * as path from "path";

const REQUIRED_STAGES = ["validate", "test", "build", "package", "deploy"];
const REQUIRED_JOBS: Record<string, string> = {
  "validate:typescript": "validate",
  "test:config": "test",
  "build:docker": "build",
  "package:tarball": "package",
  "deploy:staging": "deploy",
};

function topLevelBlock(lines: string[], key: string): string[] | undefined {
  const escaped = key.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
  const start = lines.findIndex((line) => new RegExp(`^${escaped}:\\s*$`).test(line));
  if (start < 0) return undefined;
  let end = start + 1;
  while (end < lines.length && !/^\S/.test(lines[end])) end++;
  return lines.slice(start + 1, end);
}

function readStages(lines: string[]): string[] {
  const block = topLevelBlock(lines, "stages");
  if (!block) return [];
  return block
    .map((line) => line.match(/^\s+-\s+([A-Za-z0-9_-]+)\s*(?:#.*)?$/)?.[1])
    .filter((stage): stage is string => Boolean(stage));
}

function readJobStage(lines: string[], jobName: string): string | undefined {
  const block = topLevelBlock(lines, jobName);
  if (!block) return undefined;
  return block.find((line) => /^\s{2}stage:\s*/.test(line))?.match(/^\s{2}stage:\s*([A-Za-z0-9_-]+)/)?.[1];
}

function main(): void {
  const ciPath = path.join(process.cwd(), ".gitlab-ci.yml");
  if (!fs.existsSync(ciPath)) {
    console.error(`Missing CI configuration: ${ciPath}`);
    process.exit(1);
  }
  const lines = fs.readFileSync(ciPath, "utf8").split(/\r?\n/);
  const stages = readStages(lines);
  const missingStages = REQUIRED_STAGES.filter((stage) => !stages.includes(stage));
  const wrongJobs: string[] = [];
  for (const [jobName, expectedStage] of Object.entries(REQUIRED_JOBS)) {
    if (readJobStage(lines, jobName) !== expectedStage) wrongJobs.push(`${jobName} (expected stage: ${expectedStage})`);
  }

  console.log("GitLab CI configuration validation");
  console.log(`Stages found: ${stages.join(", ") || "none"}`);
  console.log(`Missing stages: ${missingStages.join(", ") || "none"}`);
  console.log(`Missing or misplaced jobs: ${wrongJobs.join(", ") || "none"}`);
  if (missingStages.length || wrongJobs.length) {
    console.log("RESULT: FAIL");
    process.exit(1);
  }
  console.log("RESULT: PASS");
}

main();
// End of file: src/validate-config.ts

```



## Файл `scripts/register-runner.ps1`



```ps1

# File: scripts/register-runner.ps1
# Purpose: Safe placeholder commands for installing/registering GitLab Runner
# Author: Цимбалюк Р. І.

# Install GitLab Runner (example, run as administrator)
# choco install gitlab-runner

# Register runner with placeholder token (replace via CI/CD variables, never commit real token)
# gitlab-runner register `
#   --url "https://gitlab.example.com/" `
#   --registration-token "<RUNNER_REGISTRATION_TOKEN>" `
#   --executor "docker" `
#   --docker-image "node:20-alpine" `
#   --description "lab7-runner"

# Start service
# gitlab-runner run

Write-Host "Placeholder runner registration script. No real token used."

# End of file: scripts/register-runner.ps1

```



# 5. НАЛАШТУВАННЯ ЗМІННИХ І БЕЗПЕКА



У конфігурації проєкту дотримано принципів безпечної роботи із секретами в CI/CD:

- Усі чутливі параметри (`CI_REGISTRY_IMAGE`, `RUNNER_REGISTRATION_TOKEN`) винесені у змінні середовища або позначені як заповнювачі (`<RUNNER_REGISTRATION_TOKEN>`).

- Реальні токени доступу та реєстрації не потрапляють у систему контролю версій Git; у GitLab вони задаються через **Settings -> CI/CD -> Variables** із прапорцями **Protected** та **Masked**.

- У `Dockerfile` робочий контейнер запускається під непривілейованим користувачем `USER node`, а в `build:docker` увімкнено TLS для Docker-in-Docker (`DOCKER_TLS_CERTDIR: "/certs"`).

- Розгортання на `staging` (`deploy:staging`) захищене правилом `when: manual` та виконується лише з гілки `main`.



# 6. РЕЗУЛЬТАТИ ПЕРЕВІРКИ


Локально виконано npm run build і npm test; обидві команди завершилися з кодом 0. Валідатор повідомив про стадії validate, test, build, package, deploy, відсутні стадії та помилково розміщені jobs — none, результат — PASS.

Це перевірка локальної збірки й валідатора, а не справжнього GitLab pipeline. GitLab runner, Docker image push і staging deploy не запускались: для них потрібні репозиторій, credentials і цільове середовище.

![Фактичний локальний результат build і test](screenshots/build-test-summary.png)

# 7. ВИСНОВКИ

Налаштовано CI/CD-конфігурацію, Dockerfile, runner-compose та локальний валідатор. Локальні npm run build і npm test пройшли з кодом 0. Справжній GitLab pipeline, Docker push і staging deploy не запускались.

Посилання на GitHub: https://github.com/RuslanTsri/StMP





---
