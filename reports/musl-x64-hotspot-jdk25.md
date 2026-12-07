---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 05:47:16 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 53 |
| CPU Cores (end) | 60 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 13 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 11 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 53-60 cores)</summary>

```
1796640131 53
1796640136 53
1796640141 53
1796640146 53
1796640151 55
1796640156 55
1796640161 55
1796640166 56
1796640171 56
1796640176 56
1796640181 56
1796640186 56
1796640191 56
1796640196 56
1796640201 56
1796640206 56
1796640211 56
1796640216 56
1796640221 56
1796640226 56
```
</details>

---

