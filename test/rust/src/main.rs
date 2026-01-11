mod bindings;
use bindings::*;
use prost::Message;
use std::ffi::{CStr, CString};

pub mod test {
    include!(concat!(env!("OUT_DIR"), "/test.rs"));
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    println!("loading test.dll...");
    let lib_path = "../../test.dll";
    let lib = ProtoLib::new(lib_path)?;

    println!(
        "rust size_of(TestAllTypes): {}",
        std::mem::size_of::<TestAllTypes>()
    );

    let mut msg_in: TestAllTypes = unsafe { std::mem::zeroed() };
    lib.TestAllTypes_init(&mut msg_in)?;

    msg_in.single_int32 = 123;
    msg_in.single_int64 = 9876543210;
    msg_in.single_float = 123.456;
    let s_hello = CString::new("Hello Proto").unwrap();
    msg_in.single_string = s_hello.into_raw(); // leak for C to use

    let mut r_int32 = vec![10, 20, 30];
    msg_in.repeated_int32 = r_int32.as_mut_ptr();
    msg_in.repeated_int32_count = r_int32.len();

    let mut buf = vec![0u8; 4096];
    let mut writer = DynabufWriter {
        buf: buf.as_mut_ptr(),
        len: 0,
        cap: buf.len(),
        failed: false,
    };

    println!("encoding with dynabuf...");
    let success = lib.TestAllTypes_encode(&mut msg_in, &mut writer)?;
    if !success {
        panic!("encoding fail");
    }
    println!("encoded size: {}", writer.len);

    let encoded_bytes = &buf[0..writer.len];

    println!("decoding with prost...");
    let prost_msg: test::TestAllTypes = test::TestAllTypes::decode(encoded_bytes)?;

    println!("prost decoded: {:?}", prost_msg);

    assert_eq!(prost_msg.single_int32, 123);
    assert_eq!(prost_msg.single_int64, 9876543210);
    assert!((prost_msg.single_float - 123.456).abs() < 1e-5);
    assert_eq!(prost_msg.single_string, "Hello Proto");
    assert_eq!(prost_msg.repeated_int32, vec![10, 20, 30]);

    println!("dynabuf encoding verified.");

    println!("decoding with dynabuf...");
    let mut msg_out: TestAllTypes = unsafe { std::mem::zeroed() };
    lib.TestAllTypes_init(&mut msg_out)?;

    let mut reader = DynabufReader {
        buf: writer.buf,
        len: writer.len,
        pos: 0,
    };

    let success_decode = lib.TestAllTypes_decode(&mut msg_out, &mut reader)?;
    if !success_decode {
        panic!("decoding fail");
    }

    let s_out_ptr = msg_out.single_string;
    if !s_out_ptr.is_null() {
        let s = unsafe { CStr::from_ptr(s_out_ptr).to_str().unwrap() };
        assert_eq!(s, "Hello Proto");
    } else {
        panic!("c decoded string is null?");
    }

    assert_eq!(msg_out.single_int32, 123);

    lib.TestAllTypes_free(&mut msg_out)?;

    println!("encoding with prost...");
    let mut p_msg = test::TestAllTypes::default();
    p_msg.single_int32 = 999;
    p_msg.single_int64 = 111222333;
    p_msg.single_float = 99.99;
    p_msg.single_string = "Prost Encoded".to_string();
    p_msg.repeated_int32 = vec![100, 200, 300];

    let p_len = p_msg.encoded_len();
    let mut p_buf = Vec::with_capacity(p_len);
    p_msg.encode(&mut p_buf)?;
    println!("prost encoded size: {}", p_buf.len());

    println!("decoding with dynabuf...");
    let mut msg_native_out: TestAllTypes = unsafe { std::mem::zeroed() };
    lib.TestAllTypes_init(&mut msg_native_out)?;

    let mut reader_native = DynabufReader {
        buf: p_buf.as_ptr(),
        len: p_len,
        pos: 0,
    };

    let success_native_decode =
        lib.TestAllTypes_decode(&mut msg_native_out, &mut reader_native)?;
    if !success_native_decode {
        panic!("decoding fail");
    }

    assert_eq!(msg_native_out.single_int32, 999);
    assert_eq!(msg_native_out.single_int64, 111222333);

    let s_native_ptr = msg_native_out.single_string;
    if !s_native_ptr.is_null() {
        let s = unsafe { CStr::from_ptr(s_native_ptr).to_str().unwrap() };
        assert_eq!(s, "Prost Encoded");
    } else {
        panic!("c decoded string is null?");
    }

    let r_count = msg_native_out.repeated_int32_count;
    let r_ptr = msg_native_out.repeated_int32;
    let r_slice = unsafe { std::slice::from_raw_parts(r_ptr, r_count) };
    println!("repeated Int32: {:?}", r_slice);
    assert_eq!(r_slice, &[100, 200, 300]);
    println!("dynabuf decoded prost encoded correctly.");
    lib.TestAllTypes_free(&mut msg_native_out)?;
    Ok(())
}
