# AXI4-Lite Slave Interface — PS–PL Communication

## 1. Overview

Zynq UltraScale+ MPSoC 환경에서 **AXI4-Lite 기반 Custom IP**를 구현하고, Processing System(PS)과 Programmable Logic(PL) 사이의 통신 구조를 학습한 실습이다.

PS에서 두 개의 Operand를 AXI Write로 전달하고, PL에서 덧셈을 수행한 뒤, AXI Read를 통해 결과를 반환하는 구조를 구현한다.

**Objectives**
- AXI4-Lite의 5개 독립 Channel과 VALID/READY Handshake 이해
- Verilog 기반 AXI Slave Interface 구현
- Memory-Mapped Register 및 Address Decoding 이해
- Custom IP의 모듈 연결 및 Simulation 검증

## 2. Architecture

```text
PS (ARM Cortex-A53)
  │
  │ AXI4-Lite
  │
  ▼
PL: axi_add.v (Top Module)
  │
  ├── slave_axi4_lite.v
  │     │
  │     ├── AW / W : Write Request
  │     ├── B      : Write Response
  │     ├── AR     : Read Request
  │     └── R      : Read Response
  │
  │     reg_a ──┐
  │             ├──> ADDER ──> result
  │     reg_b ──┘                 │
  │                              │
  └──────── AXI Read <───────────┘
```

### Module Responsibilities

| Module | Description |
|---|---|
| `axi_add.v` | Top Module, AXI Slave 연결 및 조합논리 덧셈 |
| `slave_axi4_lite.v` | AXI Handshake, Address Decoding, Register Read/Write |
| `tb_axi_add.v` | AXI 통신 및 연산 결과 검증용 Testbench |

## 3. Register Map

Data Width는 32비트, Local Address Width는 6비트로 설정했다.

| Register | Offset | Access | Description |
|---|---|---|---|
| `REG_A` | `0x00` | Write | 첫 번째 Operand |
| `REG_B` | `0x04` | Write | 두 번째 Operand |
| `RESULT` | `0x08` | Read | `REG_A + REG_B` |

PS는 `Base Address + Offset`을 이용해 각 Register에 접근한다.

## 4. Key Implementation

### 4.1 VALID/READY Handshake

각 AXI Channel의 전송은 Clock Rising Edge에서 `VALID && READY`가 모두 1일 때 성립한다.

```verilog
assign aw_hs = S_AXI_AWVALID && S_AXI_AWREADY;
assign w_hs  = S_AXI_WVALID  && S_AXI_WREADY;
assign b_hs  = S_AXI_BVALID  && S_AXI_BREADY;
assign ar_hs = S_AXI_ARVALID && S_AXI_ARREADY;
assign r_hs  = S_AXI_RVALID  && S_AXI_RREADY;
```

### 4.2 Write Transaction

AW와 W Channel은 독립적으로 동작하므로 주소와 데이터가 서로 다른 Cycle에 도착할 수 있다.

- AW Handshake: `awaddr_reg`에 주소 저장
- W Handshake: `wdata_reg`에 데이터 저장
- 두 요청이 모두 수신되면 Address Decoding 후 Register Write
- Write 완료 후 `BVALID` Assert
- B Handshake 완료 시 응답 상태 초기화

본 실습에서는 한 번에 하나의 Write Transaction만 처리하도록 제한했다.

### 4.3 Read Transaction

- AR Handshake: 요청 주소를 Decode하여 `axi_rdata`에 데이터 저장
- `RVALID` Assert
- R Handshake 완료 시 `RVALID` Deassert

이전 Read Response가 남아 있는 동안 새로운 Read Address를 수락하지 않는다.

### 4.4 User Logic

```verilog
assign result = reg_a + reg_b;
```

덧셈은 Clock에 의해 직접 실행되는 연산이 아니라 Combinational Logic으로 구현된다. AXI Slave는 Operand의 저장과 연산 결과의 전달을 담당한다.


## 5. Design Notes & Limitations

- AW와 W를 독립적으로 수신하고 내부 Register에 저장한다.
- READY는 내부 Valid Flag와 응답 상태에 따라 결정된다.
- Write와 Read는 각각 한 번에 하나의 Transaction만 처리한다.
- `AWPROT`, `ARPROT`에 따른 접근 제어는 구현하지 않았다.
- `WSTRB`를 이용한 Partial Write는 지원하지 않으며 Full-Word Write만 사용한다.
- `BRESP`, `RRESP`는 OKAY로 고정된다.

## 6. What I Learned

- AXI4-Lite는 5개의 독립적인 Channel로 구성되며, 각 Channel은 별도의 Handshake를 수행한다.
- VALID/READY Handshake는 단순한 신호 교환이 아니라 데이터가 실제로 수락되는 시점을 정의한다.
- Register와 Valid Flag는 서로 다른 Cycle에 도착하는 요청을 관리하는 데 필요하다.
- Verilog의 Module Instantiation은 하드웨어 블록을 배치하고 연결하는 과정이다.
- Parameter를 활용하면 동일한 RTL을 다른 Data Width와 Address Width에 재사용할 수 있다.

### Further Study

- Registered READY와 Combinational READY 구현 비교
- AW/W Handshake 순서에 따른 Clock Cycle 분석
- FIFO를 이용한 Multiple Outstanding Transaction 지원
- Backpressure 상황의 Testbench 확장
