fn main() {
    prost_build::compile_protos(&["../example.proto"], &["../"]).unwrap();
}
