---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 11:26:20 EST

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
| CPU Cores (start) | 83 |
| CPU Cores (end) | 81 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 81-85 cores)</summary>

```
1797265168 83
1797265173 83
1797265178 83
1797265183 83
1797265188 83
1797265193 83
1797265198 83
1797265203 83
1797265208 83
1797265213 83
1797265218 83
1797265223 83
1797265228 85
1797265233 85
1797265238 85
1797265243 81
1797265248 81
1797265253 81
1797265258 81
1797265263 81
```
</details>

---

