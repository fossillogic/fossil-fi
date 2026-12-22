dir = include_directories('.')
cc = meson.get_compiler('c')

add_project_arguments('-D_POSIX_C_SOURCE=200809L', language: 'c')
add_project_arguments('-D_POSIX_C_SOURCE=200809L', language: 'cpp')

fossil_fi_lib = library('fossil_fi',
    files(
        'terminal.c',
        'style.c',
        'screen.c',
        'event.c',
        'window.c',
        'widget.c',
        'layout.c',
        'canvas.c',
        'animation.c'
    ),
    install: true,
    dependencies: [cc.find_library('m', required: false)],
    include_directories: dir)

fossil_fi_dep = declare_dependency(
    link_with: [fossil_fi_lib],
    include_directories: dir)

meson.override_dependency('fossil-fi', fossil_fi_dep)
