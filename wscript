top = '.'
out = 'build'

def options(ctx):
    ctx.load('pebble_sdk')

def configure(ctx):
    ctx.load('pebble_sdk')

def build(ctx):
    ctx.load('pebble_sdk')
    binaries = []
    for platform in ctx.env.TARGET_PLATFORMS:
        ctx.set_env(ctx.all_envs[platform])
        ctx.set_group(ctx.env.PLATFORM_NAME)
        app_elf = '{}/pebble-app.elf'.format(ctx.env.BUILD_DIR)
        ctx.pbl_program(source=ctx.path.ant_glob('src/**/*.c'), target=app_elf)
        binaries.append({'platform': platform, 'app_elf': app_elf})
    ctx.set_group('bundle')
    # Legacy single-file PebbleKit loader requires this exact name inside the PBW.
    ctx(rule='cp ${SRC} ${TGT}', source='src/pkjs/index.js', target='pebble-js-app.js')
    ctx.pbl_bundle(binaries=binaries, js='pebble-js-app.js')
