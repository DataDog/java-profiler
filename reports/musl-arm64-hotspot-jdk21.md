---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 11:30:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 974 |
| Sample Rate | 16.23/sec |
| Health Score | 1014% |
| Threads | 15 |
| Allocations | 842 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1092 |
| Sample Rate | 18.20/sec |
| Health Score | 1137% |
| Threads | 17 |
| Allocations | 857 |

<details>
<summary>CPU Timeline (6 unique values: 52-64 cores)</summary>

```
1796747091 52
1796747096 55
1796747101 55
1796747106 57
1796747111 57
1796747116 57
1796747121 57
1796747126 57
1796747131 57
1796747136 57
1796747141 57
1796747146 57
1796747151 59
1796747156 59
1796747161 59
1796747166 59
1796747171 61
1796747176 61
1796747181 61
1796747186 61
```
</details>

---

