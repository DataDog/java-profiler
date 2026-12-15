---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 14:54:17 EST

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
| CPU Cores (start) | 86 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 144 |
| Sample Rate | 2.40/sec |
| Health Score | 150% |
| Threads | 12 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (3 unique values: 86-96 cores)</summary>

```
1797364163 86
1797364168 86
1797364173 86
1797364178 86
1797364183 86
1797364188 86
1797364193 86
1797364198 94
1797364203 94
1797364208 96
1797364213 96
1797364218 96
1797364223 96
1797364228 96
1797364233 96
1797364238 96
1797364243 96
1797364248 96
1797364253 96
1797364258 96
```
</details>

---

