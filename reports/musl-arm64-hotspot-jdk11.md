---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 22:46:40 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 95 |
| Sample Rate | 1.58/sec |
| Health Score | 99% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 6 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797478870 32
1797478875 32
1797478880 32
1797478885 32
1797478890 32
1797478895 32
1797478900 32
1797478905 32
1797478910 32
1797478915 32
1797478920 32
1797478925 32
1797478930 32
1797478935 32
1797478940 32
1797478945 32
1797478950 32
1797478955 32
1797478960 32
1797478965 32
```
</details>

---

