---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 06:00:50 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 11 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 8 |
| Allocations | 28 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1796900101 64
1796900106 64
1796900111 64
1796900116 64
1796900121 64
1796900126 64
1796900131 64
1796900136 64
1796900141 64
1796900146 64
1796900151 64
1796900156 64
1796900161 64
1796900166 64
1796900171 64
1796900176 64
1796900181 64
1796900186 64
1796900191 64
1796900196 64
```
</details>

---

