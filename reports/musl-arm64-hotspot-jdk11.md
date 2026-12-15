---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 19:28:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 28 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 111 |
| Sample Rate | 1.85/sec |
| Health Score | 116% |
| Threads | 12 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 11 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (2 unique values: 28-64 cores)</summary>

```
1797294176 28
1797294181 28
1797294186 28
1797294191 28
1797294196 28
1797294201 28
1797294206 28
1797294211 28
1797294216 28
1797294221 28
1797294226 28
1797294231 28
1797294236 28
1797294241 28
1797294246 28
1797294251 28
1797294256 28
1797294261 28
1797294266 28
1797294271 28
```
</details>

---

