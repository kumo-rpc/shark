# Json nested

## ConstIdent

- type: shark-json
- message: ConstIdent

```input
{"name":"kRed","enum_type":"Color","enumerator":"RED"}
```

```expect
{"name":"kRed","enum_type":"Color","enumerator":"RED"}
```

## TypeName with arguments

- type: shark-json
- message: TypeName

```input
{"name":"list","arguments":[{"name":"int32"}]}
```

```expect
{"name":"list","arguments":[{"name":"int32"}]}
```

## Field with type_ref

- type: shark-json
- message: Field

```input
{"name":"x","id":1,"type_ref":{"name":"int32"}}
```

```expect
{"name":"x","id":1,"type_ref":{"name":"int32"}}
```

## Import

- type: shark-json
- message: Import

```input
{"path":"other.shark","classify":"cpp"}
```

```expect
{"classify":"cpp","path":"other.shark"}
```
