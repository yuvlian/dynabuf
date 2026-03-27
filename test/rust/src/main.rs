mod bindings;
use bindings::*;
use prost::Message;
use std::ffi::{CStr, CString};

pub mod example {
    include!(concat!(env!("OUT_DIR"), "/example.rs"));
}

const TEST_INT32: i32 = 123;
const TEST_INT64: i64 = 9876543210;
const TEST_FLOAT: f32 = 123.456;
const TEST_STRING: &str = "Hello Proto";
const TEST_REPEATED_INT32: &[i32] = &[10, 20, 30];

const TEST_MAP_KEY1: &str = "key1";
const TEST_MAP_VAL1: i32 = 42;
const TEST_MAP_KEY2: &str = "key2";
const TEST_MAP_VAL2: i32 = 43;

const TEST_NESTED_A1: i32 = 111;
const TEST_NESTED_A2: i32 = 222;

fn print_test_data_header(msg_name: &str) {
    println!("{}.single_int32 = {}", msg_name, TEST_INT32);
    println!("{}.single_int64 = {}", msg_name, TEST_INT64);
    println!("{}.single_float = {}", msg_name, TEST_FLOAT);
    println!("{}.single_string = \"{}\"", msg_name, TEST_STRING);
    println!("{}.repeated_int32 = {:?}", msg_name, TEST_REPEATED_INT32);
    println!(
        "{}.map_string_int32 = {{ \"{}\": {}, \"{}\": {} }}",
        msg_name, TEST_MAP_KEY1, TEST_MAP_VAL1, TEST_MAP_KEY2, TEST_MAP_VAL2
    );
    println!(
        "{}.map_int32_message = {{ 1: Item {{ a: {} }}, 2: Item {{ a: {} }} }}",
        msg_name, TEST_NESTED_A1, TEST_NESTED_A2
    );
}

fn test_dynabuf_to_prost(lib: &ProtoLib) -> Result<(), Box<dyn std::error::Error>> {
    println!("\n--- Test: Dynabuf Encode -> Prost Decode ---");

    let mut msg_in: Data = unsafe { std::mem::zeroed() };
    lib.Data_init(&mut msg_in)?;

    print_test_data_header("bindings::Data");

    msg_in.single_int32 = TEST_INT32;
    msg_in.single_int64 = TEST_INT64;
    msg_in.single_float = TEST_FLOAT;
    msg_in.single_string = CString::new(TEST_STRING).unwrap().into_raw();

    let mut r_int32 = TEST_REPEATED_INT32.to_vec();
    msg_in.repeated_int32 = r_int32.as_mut_ptr();
    msg_in.repeated_int32_count = r_int32.len();

    let mut map_si_entries = vec![
        Data_map_string_int32_Entry {
            key: CString::new(TEST_MAP_KEY1).unwrap().into_raw(),
            value: TEST_MAP_VAL1,
        },
        Data_map_string_int32_Entry {
            key: CString::new(TEST_MAP_KEY2).unwrap().into_raw(),
            value: TEST_MAP_VAL2,
        },
    ];
    msg_in.map_string_int32 = map_si_entries.as_mut_ptr();
    msg_in.map_string_int32_count = map_si_entries.len();

    let mut n1 = Item { a: TEST_NESTED_A1 };
    let mut n2 = Item { a: TEST_NESTED_A2 };

    let mut map_im_entries = vec![
        Data_map_int32_message_Entry {
            key: 1,
            value: &mut n1,
        },
        Data_map_int32_message_Entry {
            key: 2,
            value: &mut n2,
        },
    ];
    msg_in.map_int32_message = map_im_entries.as_mut_ptr();
    msg_in.map_int32_message_count = map_im_entries.len();

    let mut buf = vec![0u8; 4096];
    let mut writer = DynabufWriter {
        buf: buf.as_mut_ptr(),
        len: 0,
        cap: buf.len(),
        failed: false,
    };

    println!("encoding with dynabuf..");
    let success = lib.Data_encode(&mut msg_in, &mut writer)?;
    assert!(success, "Dynabuf encoding failed");
    println!("encode result = {} bytes", writer.len);

    let encoded_bytes = &buf[0..writer.len];
    let mut hex = String::with_capacity(encoded_bytes.len() * 3);
    for b in encoded_bytes {
        use std::fmt::Write;
        write!(hex, "{:02x} ", b).unwrap();
    }
    println!("encoded raw = {}", hex);

    println!("now decoding with prost..");
    let prost_msg: example::Data = example::Data::decode(encoded_bytes)?;

    print!("assert single_int32 = {}: ", TEST_INT32);
    assert_eq!(prost_msg.single_int32, TEST_INT32);
    println!("pass");
    print!("assert single_int64 = {}: ", TEST_INT64);
    assert_eq!(prost_msg.single_int64, TEST_INT64);
    println!("pass");
    print!("assert single_float = {}: ", TEST_FLOAT);
    assert!((prost_msg.single_float - TEST_FLOAT).abs() < 1e-5);
    println!("pass");
    print!("assert single_string = {}: ", TEST_STRING);
    assert_eq!(prost_msg.single_string, TEST_STRING);
    println!("pass");
    print!("assert repeated_int32 = {:?}: ", TEST_REPEATED_INT32);
    assert_eq!(prost_msg.repeated_int32, TEST_REPEATED_INT32);
    println!("pass");

    print!("assert map_string_int32 count = 2: ");
    assert_eq!(prost_msg.map_string_int32.len(), 2);
    println!("pass");
    print!(
        "assert map_string_int32[\"{}\"] = {}: ",
        TEST_MAP_KEY1, TEST_MAP_VAL1
    );
    assert_eq!(
        prost_msg.map_string_int32.get(TEST_MAP_KEY1).cloned(),
        Some(TEST_MAP_VAL1)
    );
    println!("pass");
    print!(
        "assert map_string_int32[\"{}\"] = {}: ",
        TEST_MAP_KEY2, TEST_MAP_VAL2
    );
    assert_eq!(
        prost_msg.map_string_int32.get(TEST_MAP_KEY2).cloned(),
        Some(TEST_MAP_VAL2)
    );
    println!("pass");

    print!("assert map_int32_message count = 2: ");
    assert_eq!(prost_msg.map_int32_message.len(), 2);
    println!("pass");
    print!("assert map_int32_message[1].a = {}: ", TEST_NESTED_A1);
    assert_eq!(
        prost_msg.map_int32_message.get(&1).unwrap().a,
        TEST_NESTED_A1
    );
    println!("pass");
    print!("assert map_int32_message[2].a = {}: ", TEST_NESTED_A2);
    assert_eq!(
        prost_msg.map_int32_message.get(&2).unwrap().a,
        TEST_NESTED_A2
    );
    println!("pass");

    println!("Dynabuf -> Prost test passed.");
    Ok(())
}

fn test_prost_to_dynabuf(lib: &ProtoLib) -> Result<(), Box<dyn std::error::Error>> {
    println!("\n--- Test: Prost Encode -> Dynabuf Decode ---");

    let mut p_msg = example::Data::default();
    print_test_data_header("example::Data");

    p_msg.single_int32 = TEST_INT32;
    p_msg.single_int64 = TEST_INT64;
    p_msg.single_float = TEST_FLOAT;
    p_msg.single_string = TEST_STRING.to_string();
    p_msg.repeated_int32 = TEST_REPEATED_INT32.to_vec();
    p_msg
        .map_string_int32
        .insert(TEST_MAP_KEY1.to_string(), TEST_MAP_VAL1);
    p_msg
        .map_string_int32
        .insert(TEST_MAP_KEY2.to_string(), TEST_MAP_VAL2);
    p_msg
        .map_int32_message
        .insert(1, example::Item { a: TEST_NESTED_A1 });
    p_msg
        .map_int32_message
        .insert(2, example::Item { a: TEST_NESTED_A2 });

    println!("encoding with prost..");
    let p_len = p_msg.encoded_len();
    let mut p_buf = Vec::with_capacity(p_len);
    p_msg.encode(&mut p_buf)?;
    println!("encode result = {} bytes", p_buf.len());

    let mut hex = String::with_capacity(p_buf.len() * 3);
    for b in &p_buf {
        use std::fmt::Write;
        write!(hex, "{:02x} ", b).unwrap();
    }
    println!("encoded raw = {}", hex);

    let mut msg_out: Data = unsafe { std::mem::zeroed() };
    lib.Data_init(&mut msg_out)?;

    let mut reader = DynabufReader {
        buf: p_buf.as_ptr(),
        len: p_buf.len(),
        pos: 0,
    };

    println!("now decoding with dynabuf..");
    let success = lib.Data_decode(&mut msg_out, &mut reader)?;
    assert!(success, "Dynabuf decoding failed");

    print!("assert single_int32 = {}: ", TEST_INT32);
    assert_eq!(msg_out.single_int32, TEST_INT32);
    println!("pass");
    print!("assert single_int64 = {}: ", TEST_INT64);
    assert_eq!(msg_out.single_int64, TEST_INT64);
    println!("pass");

    print!("assert single_float = {}: ", TEST_FLOAT);
    assert!((msg_out.single_float - TEST_FLOAT).abs() < 1e-5);
    println!("pass");

    print!("assert single_string = {}: ", TEST_STRING);
    let s_ptr = msg_out.single_string;
    assert!(!s_ptr.is_null());
    let s = unsafe { CStr::from_ptr(s_ptr).to_str()? };
    assert_eq!(s, TEST_STRING);
    println!("pass");

    print!("assert repeated_int32 = {:?}: ", TEST_REPEATED_INT32);
    let r_ptr = msg_out.repeated_int32;
    let r_count = msg_out.repeated_int32_count;
    let r_slice = unsafe { std::slice::from_raw_parts(r_ptr, r_count) };
    assert_eq!(r_slice, TEST_REPEATED_INT32);
    println!("pass");

    print!("assert map_string_int32 count = 2: ");
    assert_eq!(msg_out.map_string_int32_count, 2);
    println!("pass");

    let map_si_slice = unsafe {
        std::slice::from_raw_parts(msg_out.map_string_int32, msg_out.map_string_int32_count)
    };

    print!(
        "assert map_string_int32[\"{}\"] = {}: ",
        TEST_MAP_KEY1, TEST_MAP_VAL1
    );
    let e1 = map_si_slice
        .iter()
        .find(|e| unsafe { CStr::from_ptr(e.key).to_str().unwrap() == TEST_MAP_KEY1 })
        .expect("key1 not found");
    assert_eq!(e1.value, TEST_MAP_VAL1);
    println!("pass");

    print!(
        "assert map_string_int32[\"{}\"] = {}: ",
        TEST_MAP_KEY2, TEST_MAP_VAL2
    );
    let ek2 = map_si_slice
        .iter()
        .find(|e| unsafe { CStr::from_ptr(e.key).to_str().unwrap() == TEST_MAP_KEY2 })
        .expect("key2 not found");
    assert_eq!(ek2.value, TEST_MAP_VAL2);
    println!("pass");

    print!("assert map_int32_message count = 2: ");
    assert_eq!(msg_out.map_int32_message_count, 2);
    println!("pass");

    let map_im_slice = unsafe {
        std::slice::from_raw_parts(msg_out.map_int32_message, msg_out.map_int32_message_count)
    };

    print!("assert map_int32_message[1].a = {}: ", TEST_NESTED_A1);
    let e2 = map_im_slice
        .iter()
        .find(|e| e.key == 1)
        .expect("key 1 not found");
    let val2 = unsafe { &*e2.value };
    assert_eq!(val2.a, TEST_NESTED_A1);
    println!("pass");

    print!("assert map_int32_message[2].a = {}: ", TEST_NESTED_A2);
    let e3 = map_im_slice
        .iter()
        .find(|e| e.key == 2)
        .expect("key 2 not found");
    unsafe {
        assert_eq!((*e3.value).a, TEST_NESTED_A2);
    }
    println!("pass");

    lib.Data_free(&mut msg_out)?;
    println!("Prost -> Dynabuf test passed.");
    Ok(())
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    println!("Loading example.dll...");
    let lib_path = "../../example.dll";
    let lib = ProtoLib::new(lib_path)?;

    test_dynabuf_to_prost(&lib)?;
    test_prost_to_dynabuf(&lib)?;

    println!("\nall tests passed successfully!");
    Ok(())
}
