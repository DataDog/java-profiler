---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 12:08:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 8 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 5 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797526958 32
1797526963 32
1797526968 32
1797526973 32
1797526978 32
1797526984 32
1797526989 32
1797526994 32
1797526999 32
1797527004 32
1797527009 32
1797527014 32
1797527019 32
1797527024 32
1797527029 32
1797527034 32
1797527039 32
1797527044 32
1797527049 32
1797527054 32
```
</details>

---

