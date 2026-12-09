---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 13:20:46 EST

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
| CPU Cores (start) | 31 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 123 |
| Sample Rate | 2.05/sec |
| Health Score | 128% |
| Threads | 11 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (6 unique values: 29-59 cores)</summary>

```
1796840123 31
1796840128 29
1796840133 29
1796840138 46
1796840143 46
1796840148 55
1796840153 55
1796840158 55
1796840163 55
1796840168 57
1796840173 57
1796840178 57
1796840183 57
1796840188 57
1796840193 57
1796840198 57
1796840203 57
1796840208 57
1796840213 59
1796840218 59
```
</details>

---

