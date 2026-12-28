{#- Override of emmylua_doc_cli's mkdocs_template.tl (see doc/lua_api/README.md). -#}
site_name: {% if site_name %}{{ site_name }}{% else %}Docs{% endif %}

theme:
  name: material
  palette:
    primary: orange
    accent: indigo
  font:
    text: Roboto
    code: Roboto Mono

nav:
  - Home: index.md
  - Getting started: 01-Getting_started.md
  - Configuring IDE: 02-Configuring_IDE.md
{%- if modules %}
  - Modules:
{%- for item in modules %}
    - {{ item.name | split(pat=" ") | last }}: {{ item.file }}
{%- endfor %}
{%- endif %}
{%- if types %}
  - Types:
{%- for item in types %}
    - {{ item.name | split(pat=" ") | last }}: {{ item.file }}
{%- endfor %}
{%- endif %}
{%- if globals %}
  - Globals:
{%- for item in globals %}
    - {{ item.name }}: {{ item.file }}
{%- endfor %}
{%- endif %}
