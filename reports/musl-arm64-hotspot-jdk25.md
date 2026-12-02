---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-02 05:53:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 17 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 48 |
| Sample Rate | 0.80/sec |
| Health Score | 50% |
| Threads | 9 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 9 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 17-26 cores)</summary>

```
1796208502 17
1796208507 21
1796208512 21
1796208517 22
1796208522 22
1796208527 22
1796208532 22
1796208537 23
1796208542 23
1796208547 23
1796208552 23
1796208557 23
1796208562 23
1796208567 23
1796208572 23
1796208577 23
1796208582 23
1796208587 23
1796208592 23
1796208597 23
```
</details>

---

