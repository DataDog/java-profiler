---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-22 06:00:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 122 |
| Sample Rate | 2.03/sec |
| Health Score | 127% |
| Threads | 10 |
| Allocations | 79 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (4 unique values: 42-47 cores)</summary>

```
1797936942 47
1797936947 47
1797936952 47
1797936957 47
1797936962 47
1797936967 47
1797936972 47
1797936977 47
1797936982 47
1797936987 44
1797936992 44
1797936997 44
1797937003 46
1797937008 46
1797937013 46
1797937018 44
1797937023 44
1797937028 44
1797937033 44
1797937038 44
```
</details>

---

