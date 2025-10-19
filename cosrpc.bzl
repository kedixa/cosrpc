load("@rules_cc//cc:defs.bzl", "cc_library")

def _cosrpc_plugin_impl(ctx):
    src = ctx.attr.src
    bin_prefix = ctx.bin_dir.path + "/"
    pkg_prefix = src.label.package

    if pkg_prefix != "":
        pkg_prefix += "/"

    proto_info = src[ProtoInfo]
    proto_srcs = proto_info.direct_sources
    proto_path = proto_info.proto_source_root
    out_path = ctx.bin_dir.path
    include_path = out_path
    is_virtual = False

    virtual_prefix = bin_prefix + pkg_prefix
    if proto_path.startswith(virtual_prefix):
        p = proto_path.removeprefix(virtual_prefix)

        if p.startswith("_virtual_imports/"):
            out_path = proto_path
            inc_path = p.replace("_virtual_imports", "_virtual_includes", 1)
            include_path = virtual_prefix + inc_path
            is_virtual = True

    outputs = []
    headers = []
    symlinks = []

    for src in proto_srcs:
        path = src.short_path
        if not path.endswith(".proto"):
            fail("Proto file should endswith .proto, but get {}".format(path))

        path = path.removeprefix(pkg_prefix)
        path = path.removesuffix(".proto") + ".cosrpc.h"
        new_file = ctx.actions.declare_file(path)
        outputs.append(new_file)

        if not is_virtual:
            headers.append(new_file)
        else:
            sym_path = path.replace("_virtual_imports", "_virtual_includes", 1)
            sym_file = ctx.actions.declare_file(sym_path)

            headers.append(sym_file)
            symlinks.append((sym_file, new_file))

    ctx.actions.run(
        inputs = proto_srcs,
        outputs = outputs,
        executable = ctx.executable.protoc,
        arguments = [
            "--plugin=protoc-gen-cosrpc=" + ctx.executable.plugin.path,
            "--cosrpc_out=" + out_path,
            "-I" + proto_path,
        ] + [src.path for src in proto_srcs],
        tools = [ctx.executable.plugin],
    )

    if is_virtual:
        for sym_file, target_file in symlinks:
            ctx.actions.symlink(
                output = sym_file,
                target_file = target_file,
            )

        outputs.extend(headers)

    cc_info = CcInfo(
        compilation_context = cc_common.create_compilation_context(
            headers = depset(headers),
            includes = depset([include_path])
        )
    )

    cc_infos = [dep[CcInfo] for dep in ctx.attr.deps if CcInfo in dep]
    cc_infos.append(cc_info)
    merged_info = cc_common.merge_cc_infos(cc_infos = cc_infos)

    # return [merged_info, DefaultInfo(files = depset(outputs))]
    return [merged_info]

_cosrpc_plugin = rule(
    implementation = _cosrpc_plugin_impl,
    attrs = {
        "src": attr.label(
            providers = [ProtoInfo],
            mandatory = True,
        ),
        "deps": attr.label_list(
            allow_files = False,
            allow_empty = True,
            providers = [CcInfo],
        ),
        "protoc": attr.label(
            default = "@com_google_protobuf//:protoc",
            executable = True,
            cfg = "exec",
        ),
        "plugin": attr.label(
            default = "//tools:cosrpc_generator",
            executable = True,
            cfg = "exec",
        ),
    },
)

def cosrpc_cc_library(name, proto_name, deps = None):
    if deps == None:
        deps = []

    _cosrpc_plugin(
        name = name,
        src = proto_name,
        deps = deps,
    )
