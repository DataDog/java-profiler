---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 04:50:54 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 26 |
| CPU Cores (end) | 47 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 10 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 26-47 cores)</summary>

```
1797587156 26
1797587161 26
1797587166 26
1797587171 26
1797587176 28
1797587181 28
1797587186 28
1797587191 28
1797587196 28
1797587201 28
1797587206 28
1797587211 28
1797587216 28
1797587221 28
1797587226 28
1797587231 28
1797587236 37
1797587241 37
1797587246 37
1797587251 37
```
</details>

---

