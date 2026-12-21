import json
import os

top = '.'
out = 'build'

def check_resources_declared(ctx):
    """Stop the build if the app manifest has no "resources" block.

    The Pebble app on iPhone refuses to sideload a .pbw whose appinfo.json has
    no "resources" entry: it shows "error side loading app" (found 2026-12-21).
    A face that uses only system fonts still needs the block, with an empty
    list: "resources": { "media": [] }. The manifest is appinfo.json, or the
    "pebble" section of package.json in projects that have one.
    """
    root = ctx.path.abspath()
    package = os.path.join(root, 'package.json')
    if os.path.exists(package):
        with open(package) as f:
            manifest = json.load(f).get('pebble', {})
        where = 'package.json ("pebble" section)'
    else:
        with open(os.path.join(root, 'appinfo.json')) as f:
            manifest = json.load(f)
        where = 'appinfo.json'
    resources = manifest.get('resources')
    if not isinstance(resources, dict) or not isinstance(resources.get('media'), list):
        ctx.fatal('%s needs a "resources" block with a "media" list, even an empty one '
                  '("resources": { "media": [] }), or the Pebble app on iPhone refuses to '
                  'sideload the .pbw.' % where)


def options(ctx):
    ctx.load('pebble_sdk')

def configure(ctx):
    ctx.load('pebble_sdk')

def build(ctx):
    ctx.load('pebble_sdk')
    check_resources_declared(ctx)
    binaries = []
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.set_env(ctx.all_envs[platform])
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_program(source=ctx.path.ant_glob('src/**/*.c'), target=app_elf)
        binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.set_group('bundle')
    # PebbleKit JS is several modules (index.js, config.js, settings_kit.js), bundled from index.js.
    ctx.pbl_bundle(binaries=binaries,
                   js=ctx.path.ant_glob('src/pkjs/**/*.js'),
                   js_entry_file='src/pkjs/index.js')
