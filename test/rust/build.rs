fn main() {
    prost_build::compile_protos(&["../test.proto"], &["../"]).unwrap();
}
