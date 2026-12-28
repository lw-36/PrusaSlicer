{#- Override of emmylua_doc_cli's index_template.tl (see doc/lua_api/README.md). -#}
# Prusa Slicer Plugin API Documentation

Welcome to the Prusa Slicer Plugin Lua API reference. See [Getting started](01-Getting_started.md) for an introduction.
Below is the list of modules, types and global variables available.
{% if modules %}
## Modules
{% for item in modules %}
- [{{ item.name }}]({{ item.file }})
{%- endfor %}
{% endif %}
{%- if types %}
## Types
{% for item in types %}
{%- set parts = item.name | split(pat=" ") %}
- [{{ parts | last }}]({{ item.file }}){% if parts | length > 1 %} - {{ parts | first | capitalize }}{% endif %}
{%- endfor %}
{% endif %}
{%- if globals %}
## Globals
{% for item in globals %}
- [{{ item.name }}]({{ item.file }})
{%- endfor %}
{% endif %}
