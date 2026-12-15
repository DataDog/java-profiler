---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 19:28:29 EST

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
| CPU Cores (start) | 86 |
| CPU Cores (end) | 84 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 124 |
| Sample Rate | 2.07/sec |
| Health Score | 129% |
| Threads | 11 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (4 unique values: 84-94 cores)</summary>

```
1797294163 86
1797294168 88
1797294173 88
1797294178 88
1797294183 88
1797294188 88
1797294193 88
1797294198 86
1797294203 86
1797294208 86
1797294213 86
1797294218 86
1797294223 86
1797294228 86
1797294233 86
1797294238 86
1797294243 86
1797294248 94
1797294253 94
1797294258 94
```
</details>

---

