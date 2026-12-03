;; Constant expressions nested in struct.new / array.new whose kind cannot be
;; told from the receiving field's type. WABT cannot assemble GC text yet, so
;; const_expr_nested.wasm is checked in; each export returns one i32.
(module
  (type $funcref_box (struct (field funcref)))              ;; 0
  (type $fn (func (result i32)))                            ;; 1
  (type $fn_box (struct (field (ref null $fn))))            ;; 2
  (type $int_box (struct (field i32)))                      ;; 3
  (type $ints (array (mut i32)))                            ;; 4
  (type $ints_box (struct (field (ref $ints))))             ;; 5
  (type $box_box (struct (field (ref null $int_box))))      ;; 6
  (type $structref_box (struct (field structref)))          ;; 7
  (type $i31_box (struct (field i31ref)))                   ;; 8
  (type $funcrefs (array (mut funcref)))                    ;; 9
  (type $pair (struct (field i32) (field i32)))             ;; 10

  (table 1 (ref null $funcref_box))
  (global $g0 (ref $funcref_box) (struct.new $funcref_box (ref.func $seven)))
  (global $g1 (ref $fn_box) (struct.new $fn_box (ref.null nofunc)))
  (global $g2 (ref $box_box) (struct.new $box_box (ref.null $int_box)))
  (global $g3 (ref $box_box)
    (struct.new $box_box (struct.new_default $int_box)))
  (global $g4 (ref $pair) (struct.new_default $pair))
  (global $g5 (ref $ints_box)
    (struct.new $ints_box
      (array.new_fixed $ints 2 (i32.const 5) (i32.const 6))))
  (global $g6 (ref $structref_box)
    (struct.new $structref_box (struct.new $int_box (i32.const 9))))
  (global $g7 (ref $i31_box) (struct.new $i31_box (ref.i31 (i32.const 11))))
  (global $g8 (ref $funcrefs)
    (array.new $funcrefs (ref.func $seven) (i32.const 2)))
  (global $g9 (ref $fn) (ref.func $seven))
  (global $g10 (ref $fn_box) (struct.new $fn_box (global.get $g9)))
  (elem (table 0) (i32.const 0) (ref null $funcref_box)
    (item (struct.new $funcref_box (ref.func $seven))))

  (func $seven (type $fn) (i32.const 7))
  (func (export "funcref_field_is_null") (result i32)           ;; 0
    (ref.is_null (struct.get $funcref_box 0 (global.get $g0))))
  (func (export "null_func_field_is_null") (result i32)         ;; 1
    (ref.is_null (struct.get $fn_box 0 (global.get $g1))))
  (func (export "null_struct_field_is_null") (result i32)       ;; 1
    (ref.is_null (struct.get $box_box 0 (global.get $g2))))
  (func (export "nested_default") (result i32)                  ;; 0
    (struct.get $int_box 0 (struct.get $box_box 0 (global.get $g3))))
  (func (export "default_has_its_type") (result i32)            ;; 1
    (ref.test (ref $pair) (global.get $g4)))
  (func (export "array_field") (result i32)                     ;; 6
    (array.get $ints
      (struct.get $ints_box 0 (global.get $g5)) (i32.const 1)))
  (func (export "structref_field") (result i32)                 ;; 9
    (struct.get $int_box 0
      (ref.cast (ref $int_box)
        (struct.get $structref_box 0 (global.get $g6)))))
  (func (export "i31_field") (result i32)                       ;; 11
    (i31.get_s (struct.get $i31_box 0 (global.get $g7))))
  (func (export "funcref_array") (result i32)                   ;; 7
    (call_ref $fn
      (ref.cast (ref $fn)
        (array.get $funcrefs (global.get $g8) (i32.const 1)))))
  (func (export "global_get_field") (result i32)                ;; 7
    (call_ref $fn (struct.get $fn_box 0 (global.get $g10))))
  (func (export "table_elem_funcref_field") (result i32)        ;; 7
    (call_ref $fn
      (ref.cast (ref $fn)
        (struct.get $funcref_box 0 (table.get 0 (i32.const 0)))))))
